
/*
*     uarray2b.c 
*     by Carter Ng-Yu and Priyanka Onta 10/07/25
*     locality
*
*     Acts as the implementation of a UArray2b. Uses a UArray2 to represent
*     the overall Uarray, and 1-D UArrays to represent the individual blocks
*     stored in the UArray2. Access index (col, row) by finding the block at
*     index (col / blocksize, row /blocksize), within that block, access cell
*     at index (block size * (col % blocksize) + (row % blocksize)).
*/

#include<stdio.h>
#include<stdlib.h>
#include<assert.h>
#include<math.h>
#include "uarray2b.h"
#include "uarray2.h"
#include "uarray.h"


struct UArray2b_T {
        int width;
        int height;
        int blocksize;
        int size;
        UArray2_T our2DArray; /* 2D UArray holding blocks */
};

int UArray2b_width(UArray2b_T  array2b);
int UArray2b_height(UArray2b_T array2b);
int UArray2b_size(UArray2b_T  array2b);
int UArray2b_blocksize(UArray2b_T array2b);
void *UArray2b_at(UArray2b_T array2b, int column, int row);
void UArray2b_free (UArray2b_T *array2b);
void freeUArray2Helper (int col, int row, UArray2_T a, void *curr,
                        void *context);
void UArray2b_map(UArray2b_T array2b, void apply(int col, int row, 
                 UArray2b_T array2b, void *elem, void *cl), void *cl);

/********** UArray2b_new ********
*
* Allocates, initalizes, and returns a new UArray2b
*
* Parameters:
*       int width: How many rows are in the UArray2b
*       int height: How many columns are in the UArray2b
*       int size: How many bytes each element/index occupies
*       int blocksize: The blocksize of the UArray2b 
*     
*
* Return: A new UArray2b
*
* Expects:
*       int width and height can't be negative integers
*       int size should be positive int of the size of the element
*       we're storing
* Notes:
*       May CRE if blocksize is a negative number 
*       May CRE if malloc fails 
*       client is responsible for freeing memory used to allocate UArray2b 
*
************************/
UArray2b_T UArray2b_new (int width, int height, int size, int blocksize) 
{
        assert(blocksize > 0);

        /* Create a block */
        UArray_T oneBlock = UArray_new(blocksize * blocksize, size);

        /*Get width and height of our 2DArray */
        int array2bWidth = width / blocksize;
        if ((width % blocksize) != 0) {
                array2bWidth += 1;
        }
        int array2bHeight = height / blocksize;
        if ((height % blocksize) != 0) {
                array2bHeight += 1;
        }
        
        /*Create 2dArray with size of a Block and initialize with
          UArrays/Blocks */
        UArray2_T our2DArray = UArray2_new(array2bWidth, array2bHeight,
                                          sizeof(UArray_T));
        for (int i = 0; i < array2bHeight; i++)
        {
                for (int j = 0; j < array2bWidth; j++)
                {
                        UArray_T currBlock = UArray_new(blocksize * blocksize, 
                                                       size);
                        UArray_T *currIndex = UArray2_at(our2DArray, j, i);
                        *currIndex = currBlock;
                }
        }

        /* Create UArray2B with initialized values */
        UArray2b_T myStruct = (struct UArray2b_T *) 
                              (malloc(sizeof(struct UArray2b_T)));
        assert(myStruct != NULL);
        myStruct->width = width;
        myStruct->height = height;
        myStruct->blocksize = blocksize;
        myStruct->size = size;
        myStruct->our2DArray = our2DArray;

        UArray_free(&oneBlock);
        return myStruct;
}
/**********UArray2b_new_64k_block ********
* Allocates, initalizes, and returns a new UArray2b with a blocksize that is 
* as large as possible while still allowing a block to fit in 64KB of RAM
*
* Parameters:
*     int width: How many rows are in the UArray
*     int height: How many columns are in the UArray
*     int size: How many bytes each element/index occupies
*
* Return: A new UArray2b 
*
* Expects:
*       int width and height can't be negative integers
*       int size should be positive int of the size of the element
*       we're storing
* Notes:
*
************************/
UArray2b_T UArray2b_new_64K_block(int width, int height, int size) 
{
        /*if 1 cell can't fint in 64kb, make blocksize 1 */
        if (size > 65536) {
                UArray2b_T newUArray2b = UArray2b_new(width, height, size, 1);
                return newUArray2b;
        }

        /*find # of cells that can fit in a 64kb block */
        int cellsInBlock = 65536 / size;
        int blocksize = sqrt(cellsInBlock);

        UArray2b_T newUArray2b = UArray2b_new(width, height, size, blocksize);
        return newUArray2b;
}

/**********UArray2b_width********
*
* Return the width of the UArray2b
*
* Parameters:
*        UArray2b_T array2b: the UArray2b we want to get the width of
*    
*
* Return: The width of the UArray2b
*
* Expects:
*       UArray2b should be a valid UArray2 with width >= 0
*  
* Notes:
*       May CRE if T UArray2 is NULL
*   
************************/
int UArray2b_width(UArray2b_T array2b) 
{
        assert(array2b != NULL);
        return array2b->width;
}

/**********UArray2b_height********
*
* Return the height of the UArray2b
*
* Parameters:
*        UArray2b_T array2b: the UArray2b we want to get the height of
*    
*
* Return: The height of the UArray2b
*
* Expects:
*       UArray2b should be a valid UArray2 with a height >= 0 
*  
* Notes:
*       May CRE if UArray2b is NULL
*   
************************/
int UArray2b_height(UArray2b_T array2b) 
{
        assert(array2b != NULL);
        return array2b->height;
}

/**********UArray2b_size********
*
* Return the number of bytes allocated to be stored in one slot of the UArray2b
*
* Parameters:
*       UArray2b_T array2b: the UArray2b we want to get the size of
*    
* Return:
*         The number of bytes allocated to be stored in one slot of the
*         UArray2b
*
* Expects:
*       a valid UArray2b_T for array2b
*
* Notes:
*       May CRE if array2b is NULL
*
************************/
int UArray2b_size(UArray2b_T array2b) 
{
        assert(array2b != NULL);
        return array2b->size;
}


/**********UArray2b_blocksize********
*
* Return the blocksize of the UArray2b
*
* Parameters:
*       UArray2b_T array2b: the UArray2b we want to get the blocksize of
*    
* Return:
*         The blocksize of the UArray2b
*
* Expects:
*       a valid UArray2b_T for array2b
*
* Notes:
*       May CRE if array2b is NULL
*
************************/
int UArray2b_blocksize(UArray2b_T array2b) 
{
        assert(array2b != NULL);
        return array2b->blocksize;
}

/**********UArray2b_at********
*
* Identify and return the element at a specific index
*
* Parameters:
*     UArray2b_T array2b: The UArray2b to retrieve the element from
*     int col: The column of the desired index in the UArray2
*     int row: The row of the desired index in the UArray2
*
* Return: A void pointer to the element at the specific index
*
* Expects:
*       array2b is a valid UArray2b and does not point to NULL
*       int col and int row are both greater than or equal to 0
*       int col and int row correspond to a valid index
* Notes:
*       May return NULL if there is nothing stored in the desired index
*       May CRE if provided index does not exist in the UArray2
*       May CRE if T UArray2 is NULL
*      
************************/
void *UArray2b_at(UArray2b_T array2b, int column, int row) 
{
        /* Check if indicie is in bounds of the blocked array*/
        assert(array2b != NULL);
        assert(column < UArray2b_width(array2b));
        assert(row < UArray2b_height(array2b));

        int blocksize = array2b->blocksize; 
        int blockColumn = column / blocksize; 
        int blockRow = row / blocksize;

        UArray_T *indexedBlock = UArray2_at(array2b->our2DArray, blockColumn,
                                           blockRow);

        int innerColumn = column % blocksize;
        int innerRow = row % blocksize;
        /* Find the inner index inside the block (turning the col row into
        a 0 index)*/
        int index = innerRow * blocksize + innerColumn;

        return UArray_at(*indexedBlock, index);   
}

/**********UArray2b_free********
*
* Frees the memory allocated in the UArray2b
*
* Parameters: T
*        UArray2b_T *array2b: A pointer to the UArray2b that we want to free
*    
* Return: 
*       nothing
*
* Expects:
*        Pointer to a valid UArray
*  
* Notes:
*       CRE if UArray2b_T or *array2b is NULL
************************/
void UArray2b_free (UArray2b_T *array2b)
{
        assert(array2b != NULL);
        UArray2_T UArray2 = (*array2b)->our2DArray;

        //Free the 1D Uarrays inside
        void (*func_ptr)(int, int, UArray2_T, void* ,void*);
        func_ptr = &freeUArray2Helper;
        char empty;
        UArray2_map_row_major(UArray2, func_ptr, &empty);

        //Free the 2Darray represeentation
        UArray2_free(&UArray2);

        //free the Uarray2b struct    
        free(*array2b);
}

/**********freeUArray2Helper********
*
* Frees the memory allocated in the UArray2b
*
* Parameters: 
*        int col: represents the col of the UArray2b (casted to void)
*        int row: represents the row of the UArray2b (casted to void)
*        void *curr: A pointer to the curr element of the UArray2b
*        void *context: A context pointer that allows the client to pass in
*                       extra data if needed (casted to void)
*    
* Return: 
*       nothing 
*
* Expects:
*        Pointer to a valid UArray
*  
* Notes:
*       may CRE if UArray2b_T or *array2b is NULL
************************/
void freeUArray2Helper (int col, int row, UArray2_T a, void *curr,
                        void *context) {

        UArray_T *currBlock = (UArray_T*)curr;
        UArray_free(currBlock);
        (void)col;
        (void)row;
        (void)a;
        (void)context;
}


/**********UArray2b_map********
*
* Maps through the 2D array block by block 
*
* Parameters: 
*        int col: represents the col of the UArray2b (casted to void)
*        int row: represents the row of the UArray2b (casted to void)
*        void *curr: A pointer to the curr element of the UArray2b
*        void *context: A context pointer that allows the client to pass in
*                       extra data if needed (casted to void)
*    
* Return: 
*       nothing 
*
* Expects:
*        Pointer to a valid UArray
*  
* Notes:
*       may CRE if UArray2b_T or *array2b is NULL
************************/
void UArray2b_map(UArray2b_T array2b, void apply(int col, int row, 
                 UArray2b_T array2b, void *elem, void *cl), void *cl) 
{
        assert(array2b != NULL);
        UArray2_T UArray2 = (*array2b).our2DArray;
        int blocksize = (*array2b).blocksize;

        /* j represents the row index and i represents the column index */
        for(int j = 0; j < UArray2_height(UArray2); j++) {
                for(int i = 0; i < UArray2_width(UArray2); i++) {
                        UArray_T *block = UArray2_at(UArray2, i, j);
                        assert(block != NULL);
                        /* goes through the cells within a block */
                        for (int z = 0; z < blocksize * blocksize; z++) {
                                int col = i * blocksize + (z % blocksize);
                                int row = j * blocksize + (z / blocksize);
                                /* checks the bounds of the array */
                                if ((col < UArray2b_width(array2b)) && 
                                    (row < UArray2b_height(array2b))) {
                                        void *p1 = UArray_at(*block, z);
                                        apply(col, row, array2b, p1, cl);
                                }
                        }
                }
        }
}