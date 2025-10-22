
/*
*     uarray.h 
*     by cs40 course website 
*     
*
*     Acts as the interface of a UArray2
*/

#include "uarray.h"
#ifndef ARRAY2_INCLUDED
#define ARRAY2_INCLUDED
#define T UArray2_T
typedef struct T *T;


/*
* Element (i, j) in the world of ideas maps to
* rows[j][i] where the square brackets stand for access
* to a Hanson UArray_T
*/
struct T {
       int width, height;
       int size;
       UArray_T rows; /* UArray_T of 'height' UArray_Ts,
                         each of length 'width' and size 'size' */
};


typedef void UArray2_applyfun(int i, int j, T array2, void *elem, void *cl);
typedef void UArray2_mapfun(T array2, UArray2_applyfun apply, void *cl);


extern T     UArray2_new   (int width, int height, int size);
extern void  UArray2_free  (T *array2);
extern int   UArray2_width (T array2);
extern int   UArray2_height(T array2);
extern int   UArray2_size  (T array2);
extern void *UArray2_at    (T array2, int i, int j);
extern void  UArray2_map_row_major(T array2, UArray2_applyfun apply, void *cl);
extern void  UArray2_map_col_major(T array2, UArray2_applyfun apply, void *cl);


#endif

