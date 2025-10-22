/*
*      a2plain.c 
*      by Carter Ng-Yu and Priyanka Onta 10/07/25
*      locality
*
*      Acts as the implementation of plain methods. Uses a UArray2 to
*      represent a 2D array. Stores all function pointeres in a struct that
*      allows client to call functions using the struct.
*/


#include <string.h>
#include <a2plain.h>
#include "uarray2.h"


typedef A2Methods_UArray2 A2;
/************************************************/
/* Define a private version of each function in */
/* A2Methods_T that we implement.               */
/************************************************/

/********** new ********
*
* Allocates, initalizes, and returns a new UArray2
*
* Parameters:
*     int width: How many rows are in the UArray
*     int height: How many columns are in the UArray
*     int size: How many bytes each element/index occupies
*
* Return: A new UArray2
*
* Expects:
*       int width and height can't be negative integers
*       int size should be positive int of the size of the element we're 
*       storing
* Notes:
*       May CRE if malloc fails (within UArray2_new)
************************/
static A2Methods_UArray2 new(int width, int height, int size)
{
       return UArray2_new(width, height, size);
}

/********** new_with_blocksize ********
*
* Allocates, initalizes, and returns a new UArray2 
*
* Parameters:
*     int width: How many rows are in the UArray
*     int height: How many columns are in the UArray
*     int size: How many bytes each element/index occupies
*     int blocksize: The length of a side of a block
*
* Return: A new UArray2
*
* Expects:
*       int width and height can't be negative integers
*       int size should be positive int of the size of the element we're 
*       storing
* Notes:
*       May CRE if malloc fails (within UArray2_new)
************************/
static A2Methods_UArray2 new_with_blocksize(int width, int height, int size,
                                            int blocksize)
{
       (void)blocksize;
       return UArray2_new(width, height, size);
}

/********** a2free ********
*
* Frees the memory allocated in the UArray2
*
* Parameters:
*        A2 *array2: A pointer to the UArray2 that we want to free
*    
* Return: nothing
*
* Expects:
*        Pointer to a valid UArray2
*  
* Notes:
*       May CRE if UArray2 points to NULL (within UArray2_free)
************************/
static void a2free(A2 *array2)
{
       UArray2_free((UArray2_T *) array2);
}

/********** width ********
*
* Return the width of the UArray 
*
* Parameters:
*        A2 array: the UArray2 we want to get the width of
*    
*
* Return: 
*      The width of the array2
*
* Expects:
*       array2 should be a valid UArray2 with a width/height greater than 0
*  
* Notes:
*       May CRE if UArray2 points to NULL (within UArray2_width)
*   
************************/
static int width(A2 array2)
{
       return UArray2_width(array2);
}

/********** height *******
*
* Return the height of the UArray 
*
* Parameters:
*        A2 array2: the UArray we want to get the height of
*    
*
* Return: The height of the UArray2
*
* Expects:
*       array2 should be a valid Uarray2 with a width/height greater than 0
* Notes:
*       May CRE if UArray2 points to NULL (within UArray2_height)
************************/
static int height(A2 array2)
{
       return UArray2_height(array2);
}

/********** size ********
*
* Return the size of a slot in array2
*
* Parameters:
*       A2 array2: the UArray2 we want to get the size of
*    
* Return: 
*      The size of slot in the array2
* Expects:
*
* Notes:
*
************************/
static int size(A2 array2)
{
       return UArray2_size(array2);
}

/********** blocksize ********
*
* Return the length of a side of a block in the UArray2
*
* Parameters:
*       A2 array2: the UArray2 we want to get the blocksize of
*    
* Return: 
*      returns the blocksize of a UArray2
* Expects:
*
* Notes:
*     the blocksize of a A2 plain array will always be 1 
*
************************/
static int blocksize(A2 array2)
{
       (void)array2;
       return 1;
}

/********** at ********
*
* Identify and return the element at a specific index
*
* Parameters:
*     A2 array2: The A2 array to retrieve the element from
*     int col: The column of the desired index in the UArray2
*     int row: The row of the desired index in the UArray2
*
* Return: A void pointer to the element at the specific index
*
* Expects:
*       UArray2 is a valid UArray2 and does not point to NULL
*       int col and int row are both greater than or equal to 0
*       int col and int row correspond to a valid index
* Notes:
*       May CRE if UArray2 points to NULL (within UArray2_at)
************************/
static A2Methods_Object *at(A2 array2, int col, int row)
{
       return UArray2_at(array2, col, row);
}



typedef void applyfun(int i, int j, UArray2_T array2, void *elem, void *cl);


static void map_row_major(A2Methods_UArray2 uarray2,
                         A2Methods_applyfun apply,
                         void *cl)
{
       UArray2_map_row_major(uarray2, (UArray2_applyfun*)apply, cl);
}


static void map_col_major(A2Methods_UArray2 uarray2,
                         A2Methods_applyfun apply,
                         void *cl)
{
       UArray2_map_col_major(uarray2, (UArray2_applyfun*)apply, cl);
}


struct small_closure {
       A2Methods_smallapplyfun *apply;
       void                    *cl;
};


static void apply_small(int i, int j, UArray2_T uarray2,
                       void *elem, void *vcl)
{
       struct small_closure *cl = vcl;
       (void)i;
       (void)j;
       (void)uarray2;
       cl->apply(elem, cl->cl);
}


static void small_map_row_major(A2Methods_UArray2        a2,
                               A2Methods_smallapplyfun  apply,
                               void *cl)
{
       struct small_closure mycl = { apply, cl };
       UArray2_map_row_major(a2, apply_small, &mycl);
}


static void small_map_col_major(A2Methods_UArray2        a2,
                               A2Methods_smallapplyfun  apply,
                               void *cl)
{
       struct small_closure mycl = { apply, cl };
       UArray2_map_col_major(a2, apply_small, &mycl);
}

static struct A2Methods_T uarray2_methods_plain_struct = {
       new,
       new_with_blocksize,
       a2free,
       width,
       height,
       size,
       blocksize,
       at,
       map_row_major,                   // map_row_major
       map_col_major,                   // map_col_major
       NULL,                            // map_block_major
       map_row_major,                   //map_default
       small_map_row_major,           
       small_map_col_major,                  
       NULL,                            //small_map_block_major
       small_map_row_major,             //small_map_default
};

// finally the payoff: here is the exported pointer to the struct
A2Methods_T uarray2_methods_plain = &uarray2_methods_plain_struct;