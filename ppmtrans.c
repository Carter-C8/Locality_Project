/*
*     ppmtrans.c 
*     by Carter Ng-Yu and Priyanka Onta 10/07/25
*     locality
*
*     Acts as the implementation of ppmtrans which takes provided commands to 
*     transform a provided ppm image. Ppmtrans can switch mapping types and 
*     methods if the command is provided. Ppmtrans can rotate, flip, and 
*     transpose images, printing the raw binary output to stdout or a provided
*     output file. Also records the time used for the command and stores it in
*     a provided output file if the -time command is used.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include "assert.h"
#include "a2methods.h"
#include "a2plain.h"
#include "a2blocked.h"
#include "pnm.h"
#include "cputiming.h"

#define SET_METHODS(METHODS, MAP, WHAT) do {                  \
      methods = (METHODS);                                    \
      assert(methods != NULL);                                \
      map = methods->MAP;                                     \
      if (map == NULL) {                                      \
              fprintf(stderr, "%s does not support "          \
                              WHAT "mapping\n",               \
                              argv[0]);                       \
              exit(EXIT_FAILURE);                             \
      }                                                       \
} while (false)

static void
usage(const char *progname)
{
      fprintf(stderr, "Usage: %s [-rotate <angle>] "
                      "[-{row,col,block}-major] "
                      "[-time time_file] "
                      "[filename]\n",
                      progname);
      exit(EXIT_FAILURE);
}

/* struct Pair allows us to pass both A2Methods methods and our UArray into 
   our apply functions as one pointer */
struct Pair {
      A2Methods_T methods;
      A2Methods_UArray2 rotatedPixmap;
};

/* Function Declarations */
FILE* openFile(char *fileName);
void rotateZero(Pnm_ppm ourPixmap, char *time_file_name);
void rotateNinety(Pnm_ppm ourPixmap, A2Methods_T methods,
                  A2Methods_mapfun *map, char *time_file_name);
void rotateNinetyApply(int col, int row, A2Methods_UArray2 array, 
                       void *currPixel, void *pairStruct);
void rotateOneEighty(Pnm_ppm ourPixmap, A2Methods_T methods, 
                     A2Methods_mapfun *map, char *time_file_name);
void rotateOneEightyApply(int col, int row, A2Methods_UArray2 array, 
                          void *currPixel, void *pairStruct);
void rotateTwoSeventy(Pnm_ppm ourPixmap, A2Methods_T methods,
                      A2Methods_mapfun *map, char *time_file_name);
void flipHorizontal(Pnm_ppm ourPixmap, A2Methods_T methods,
                    A2Methods_mapfun *map, char *time_file_name);
void flipHorizontalApply(int col, int row, A2Methods_UArray2 array, 
                         void *currPixel, void *pairStruct);
void flipVertical(Pnm_ppm ourPixmap, A2Methods_T methods,
                  A2Methods_mapfun *map, char *time_file_name);
void flipVerticalApply(int col, int row, A2Methods_UArray2 array, 
                       void *currPixel, void *pairStruct);
void transposeImage(Pnm_ppm ourPixmap, A2Methods_T methods,
                    A2Methods_mapfun *map, char *time_file_name);
void processCommands(Pnm_ppm ourPixmap, A2Methods_T methods,
                     A2Methods_mapfun *map, char *time_file_name, int rotation,
                     char *flip, bool transpose, bool rotate);
void mapTimeHelper(void (*commandApply)(int col, int row,
                                        A2Methods_UArray2 array, 
                                        void *currPixel, void *pairStruct),
                   Pnm_ppm ourPixmap, A2Methods_T methods, 
                   A2Methods_mapfun *map, char *time_file_name,
                   struct Pair ourPair, A2Methods_UArray2 rotatedPixmap);

/********** main ********
*
* Reads in a provided corrupted PGM file, uncorrupts it, and prints to stdout
* a "raw" PGM with a header
*
* Parameters:
*      int argc:              number of command line arguments
*      char *argv[]:          array of command line arguments
*
* Return: Terminates with EXIT_SUCCESS, terminates with EXIT_FAILURE if invalid
*         input is provided (not a command or filename)
*
* Expects:
*       a valid filename to be provided (either by commandline or stdin)
*       a valid ppm to be provided
*       valid input/commands to be provided
*       methods and map should not point to NULL
*
* Notes:
*      WILL CRE if an invalid ppm is provided 
*      Will CRE if methods is NULL
*      Will CRE if map is NULL
*      Will CRE if filename does not represent a valid file
*      Will print to stderr and terminate with EXIT_FAILURE if unknown command, 
*      too many arguments, or no output file was provided for -time
*    
************************/
int main(int argc, char *argv[])
{
        char *time_file_name = NULL;
        int   rotation       = 0;
        int   i;

        /* Create variables to store commands, file pointer, and our Pixmap */
        char *flip = NULL;
        bool rotate = false;
        bool transpose = false;
        FILE *fPointer = NULL;
        Pnm_ppm ourPixmap;

        /* default to UArray2 methods */
        A2Methods_T methods = uarray2_methods_plain;
        assert(methods != NULL);

        /* default to best map */
        A2Methods_mapfun *map = methods->map_default;
        assert(map != NULL);

        /* Loop through input to get commands and filename */
        for (i = 1; i < argc; i++) {
                if (*argv[i] != '-' && fPointer == NULL) {
                        fPointer = openFile(argv[i]);
                } else if (strcmp(argv[i], "-row-major") == 0) {
                        SET_METHODS(uarray2_methods_plain, map_row_major,
                                    "row-major");
                } else if (strcmp(argv[i], "-col-major") == 0) {
                        SET_METHODS(uarray2_methods_plain, map_col_major,
                                    "column-major");
                } else if (strcmp(argv[i], "-block-major") == 0) {
                        SET_METHODS(uarray2_methods_blocked, map_block_major,
                                    "block-major");
                } else if (strcmp(argv[i], "-rotate") == 0) {
                        if (!(i + 1 < argc)) {      /* no rotate value */
                                usage(argv[0]);
                        }
                        char *endptr;
                        rotation = strtol(argv[++i], &endptr, 10);
                        if (!(rotation == 0 || rotation == 90 ||
                              rotation == 180 || rotation == 270)) {
                                fprintf(stderr,
                                        "Rotation must be 0, 90 180 or 270\n");
                                usage(argv[0]);
                        }
                        if (!(*endptr == '\0')) {    /* Not a number */
                                usage(argv[0]);
                        }
                        /* Store bool to remember to execute rotate command */
                        rotate = true;
                } else if (strcmp(argv[i], "-flip") == 0) {
                        if (!(i + 1 < argc)) {      /* no flip value */
                                usage(argv[0]);
                        }
                        if (!(strcmp(flip, "horizontal") == 0 ||
                              strcmp(flip, "vertical") == 0)) {
                                usage(argv[0]);
                        }
                        /* Store the type of flip to execute */
                        flip = argv[++i];
                } else if (strcmp(argv[i], "-transpose") == 0) {
                        transpose = true;
                } else if (strcmp(argv[i], "-time") == 0) {
                        if (!(i + 1 < argc)) {      /* no time file */
                                usage(argv[0]);
                        }
                        time_file_name = argv[++i];
                } else if (*argv[i] == '-') {
                        fprintf(stderr, "%s: unknown option '%s'\n", argv[0],
                                argv[i]);
                        usage(argv[0]);
                } else if (argc - i > 1) {
                        fprintf(stderr, "Too many arguments\n");
                        usage(argv[0]);
                } else {
                        break;
                }
        }

        /* Start processing all commands after checking for a filename in 
           stdin */
        if (fPointer == NULL) {
                char *fileName = NULL;
                scanf("%s", fileName);
                fPointer = openFile(fileName);
        }

        /* Read in the pixmap from the file, then process/execute commands */
        ourPixmap = Pnm_ppmread(fPointer, methods);
        processCommands(ourPixmap, methods, map, time_file_name, rotation,
                        flip, transpose, rotate);
                        
        /* Free memory */
        Pnm_ppmfree(&ourPixmap);
        fclose(fPointer);
        return EXIT_SUCCESS;
}

/**********processCommands********
*
* Checks all provided commands, executing rotates, flips, time, and transposes.
* Output will be written to the provided output files or stdout.
*
* Parameters:
*      Pnm_ppm ourPixmap:       ppm to execute command on
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
*      int rotation:            how many degrees to rotate the ppm
*      char *flip:              the type of flip to perform (vertical or 
*                                                            horizontal)
*      bool transpose:          true if transpose command was inputted, false
*                               if transpose command was not inputted
*      bool rotate:             true if rotate command was inputted, false if
*                               rotate command was not inputted
* Return:
*        nothing
*
* Expects:
*       ourPixmap to not point to NULL
*       methods to not point to NULL
*       map to not point to NULL
*
* Notes:
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
*       Will CRE if ourPixmap, methods, or map points to NULL
*    
************************/
void processCommands(Pnm_ppm ourPixmap, A2Methods_T methods,
                     A2Methods_mapfun *map, char *time_file_name, int rotation,
                     char *flip, bool transpose, bool rotate)
{
        assert(ourPixmap != NULL && methods != NULL && map != NULL);

        /* Check for rotate commands, executing them if needed */
        if (rotate == true) {
                if (rotation == 0) {
                        rotateZero(ourPixmap, time_file_name);
                } else if (rotation == 90) {
                        rotateNinety(ourPixmap, methods, map, time_file_name);
                } else if (rotation == 180) {
                        rotateOneEighty(ourPixmap, methods, map, 
                                        time_file_name);
                } else if (rotation == 270) {
                        rotateTwoSeventy(ourPixmap, methods, map, 
                                         time_file_name);
                }
        }
        /* Check for flip commands, executing them if needed */
        if (flip != NULL) {
                if (strcmp(flip, "horizontal") == 0) {
                        flipHorizontal(ourPixmap, methods, map, 
                                       time_file_name);
                } else if (strcmp(flip, "vertical") == 0) {
                        flipVertical(ourPixmap, methods, map, time_file_name);
                }
        }
        /* Check for transpose commands, executing them if needed */
        if (transpose == true) {
                transposeImage(ourPixmap, methods, map, time_file_name);
        }
}

/**********openFile********
*
* Opens a file for reading
*
* Parameters:
*      char *fileName: a char pointer to the filename of the file we want to
*                      open
*
* Returns:
*       FILE pointer
*
* Expects:
*       filename to be the name of a valid file
* Notes:
*        Terminates with EXIT_FAILURE if file cannot be opened
*    
************************/
FILE* openFile(char *fileName)
{
      FILE *fPointer;
      fPointer = fopen(fileName, "r");
      if (fPointer == NULL) {
              fprintf(stderr, "Provided file could not be opened\n");
              exit(EXIT_FAILURE);
      }
      return fPointer;
}

/**********rotateZero********
*
* Takes an image and rotates it 0 degrees, prints out the raw Pnm file in 
* binary to provided output file or stdout. If time command was inputted,
* records total time and time per pixel, printing to output file
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to rotate 0 degrees
*      char *time_file_name:    name of the provided time output file
*
* Return:
*        nothing
*
* Expects:
*       ourPixmap to not point to NULL
*    
* Notes:
*       May CRE if ourPixmap points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
************************/
void rotateZero(Pnm_ppm ourPixmap, char *time_file_name)
{
        assert(ourPixmap != NULL);
        if (time_file_name != NULL) {
                FILE *fpointer = fopen(time_file_name, "w");
                fprintf(fpointer, "TOTAL TIME: 0\nTIME PER PIXEL: 0\n");
        }
        Pnm_ppmwrite(stdout, ourPixmap);
}

/**********rotateNinety********
*
* Takes an image and rotates it 90 degrees, prints out the raw Pnm file in 
* binary to provided output file or stdout. If time command was inputted,
* records total time and time per pixel, printing to output file
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to rotate 90 degrees
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
*
* Return: nothing
*
* Expects:
*       ourPixmap, methods, and map to not point to NULL
*       
*       
*    
* Notes:
*       May CRE if ourPixmap, methods, or map points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
************************/
void rotateNinety(Pnm_ppm ourPixmap, A2Methods_T methods,
                  A2Methods_mapfun *map, char *time_file_name)
{
        assert(ourPixmap != NULL && methods != NULL && map != NULL);

        /* Gets the member variables for the new "rotated" pixmap */
        int size = methods->size(ourPixmap->pixels);
        int width = methods->width(ourPixmap->pixels);
        int height = methods->height(ourPixmap->pixels);
        /* Create a new pixmap, switch the width and height for a 90 rotation*/
        A2Methods_UArray2 rotatedPixmap = methods->new(height, width, size);

        /* Create a Pair that holds the methods and the new pixmap to input
           rotated pixels into */
        struct Pair ourPair;
        ourPair.methods = methods;
        ourPair.rotatedPixmap = rotatedPixmap;

        /* if the timer command is called, start the timer right as we start 
           mapping, if the timer command is not called, just start mapping */
        if (time_file_name != NULL) {
                mapTimeHelper(rotateNinetyApply, ourPixmap, methods, map,
                              time_file_name, ourPair, rotatedPixmap);
        } else {
                map(ourPixmap->pixels, &rotateNinetyApply, &ourPair);
        }

        methods->free(&ourPixmap->pixels);
        /* set the member variables to the dimensions of the rotated image,
           then print the rotated binary Ppm file */
        ourPixmap->pixels = rotatedPixmap;
        ourPixmap->width = height;
        ourPixmap->height = width;
        Pnm_ppmwrite(stdout, ourPixmap);
}


/**********rotateNinetyApply********
*
* The apply function that will rotate each pixel 90 degrees, putting rotated
* pixels into the new rotated pixmap
*
* Parameters:
*      int col:       the curr col of the UArray we're on
*      int row:       the curr row of the UArray we're on
*      A2Methods_UArray2 array:  The 2D array representing the original image
*      void *currPixel:       the curr pixel of the Uarray we're in
*      void *pairStruct:      Struct containing current methods and the new
*                             pixmap we are storing rotated pixels in
* Return: nothing
*
* Expects:
*      pairStruct to not point to NULL
* Notes:
*      May CRE if pairStruct points to NULL
*    
************************/
void rotateNinetyApply(int col, int row, A2Methods_UArray2 array,
                      void *currPixel, void *pairStruct)
{
        assert(pairStruct != NULL);
        /* add the curr pixel to the rotated index in the new pixmap */
        struct Pnm_rgb *curr = currPixel;
        struct Pair *ourPair = pairStruct;
        int height = ourPair->methods->height(array);
        struct Pnm_rgb *dest = ourPair->methods->at(ourPair->rotatedPixmap,
                                                    height-row-1, col);
        *dest = *curr;
}

/**********rotateOneEighty********
*
* Takes an image and rotates it 180 degrees, prints out the raw Pnm file in 
* binary to provided output file or stdout. If time command was inputted,
* records total time and time per pixel, printing to output file
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to rotate 180 degrees
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
*
* Return: nothing
*
* Expects:
*       ourPixmap, methods, and map to not point to NULL
*    
* Notes:
*       May CRE if ourPixmap, methods, or map points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
************************/
void rotateOneEighty(Pnm_ppm ourPixmap, A2Methods_T methods,
                     A2Methods_mapfun *map, char *time_file_name)
{

        assert(ourPixmap != NULL && methods != NULL && map != NULL);
        
        /* Gets the member variables for the new "rotated" pixmap */
        int size = methods->size(ourPixmap->pixels);
        int width = methods->width(ourPixmap->pixels);
        int height = methods->height(ourPixmap->pixels);

        /* Create a new pixmap to store the rotated image */
        A2Methods_UArray2 rotatedPixmap = methods->new(width, height, size);

        /* Create a Pair that holds the methods and the new pixmap to input
           rotated pixels into */
        struct Pair ourPair;
        ourPair.methods = methods;
        ourPair.rotatedPixmap = rotatedPixmap;
    
        /* if the timer command is called, start the timer right as we start 
           mapping, if the timer command is not called, just start mapping */
        if (time_file_name != NULL) {
                mapTimeHelper(rotateOneEightyApply, ourPixmap, methods, map,
                              time_file_name, ourPair, rotatedPixmap);
        } else {
                map(ourPixmap->pixels, &rotateOneEightyApply, &ourPair);
        }
    
        methods->free(&ourPixmap->pixels);
        /* set the member variables to the dimensions of the rotated image,
           then print the rotated binary Ppm file */
        ourPixmap->pixels = rotatedPixmap;
        Pnm_ppmwrite(stdout, ourPixmap);
}

/**********rotateOneEightyApply********
*
* The apply function that will rotate each pixel 180 degrees, putting rotated
* pixels into the new rotated pixmap
*
* Parameters:
*      int col:       the curr col of the UArray we're on
*      int row:       the curr row of the UArray we're on
*      A2Methods_UArray2 array:  The 2D array representing the original image
*      void *currPixel:       the curr pixel of the Uarray we're in
*      void *pairStruct:      Struct containing current methods and the new
*                             pixmap we are storing rotated pixels in
* Return: nothing
*
* Expects:
*      pairStruct to not point to NULL
* Notes:
*      May CRE if pairStruct points to NULL
*    
************************/
void rotateOneEightyApply(int col, int row, A2Methods_UArray2 array,
                          void *currPixel, void *pairStruct)
{
        assert(pairStruct != NULL);
        /* add the curr pixel to the rotated index in the new pixmap */
        struct Pnm_rgb *curr = currPixel;
        struct Pair *ourPair = pairStruct;
        int height = ourPair->methods->height(array);
        int width = ourPair->methods->width(array);
        struct Pnm_rgb *dest = ourPair->methods->at(ourPair->rotatedPixmap,
                                                    width-col-1, height-row-1);
        *dest = *curr;
}

/**********rotateTwoSeventy********
*
* Takes an image and rotates it 270 degrees, prints out the raw Pnm file in 
* binary to provided output file or stdout. If time command was inputted,
* records total time and time per pixel, printing to output file
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to rotate 270 degrees
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
*
* Return: nothing
*
* Expects:
*       ourPixmap, methods, and map to not point to NULL
*    
* Notes:
*       May CRE if ourPixmap, methods, or map points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
************************/
void rotateTwoSeventy(Pnm_ppm ourPixmap, A2Methods_T methods,
                    A2Methods_mapfun *map, char *time_file_name)
{
        assert(ourPixmap != NULL && methods != NULL && map != NULL);
        
        /* Gets the member variables for the new "rotated" pixmap */
        int size = methods->size(ourPixmap->pixels);
        int width = methods->width(ourPixmap->pixels);
        int height = methods->height(ourPixmap->pixels);

        /* Create a new pixmap to store the rotated image for first 180 
           degrees */
        A2Methods_UArray2 rotatedPixmap = methods->new(width, height, size);

        /* Create a Pair that holds the methods and the new pixmap to input
           rotated pixels into */
        struct Pair ourPair;
        ourPair.methods = methods;
        ourPair.rotatedPixmap = rotatedPixmap;

        /* Create a new pixmap to store the rotated image for the last 90 
           degrees */
        A2Methods_UArray2 rotatedPixmap2 = methods->new(height, width, size);

        /* if the timer command is called, start the timer right as we start 
           mapping, if the timer command is not called, just start mapping */
        CPUTime_T timer = CPUTime_New();
        double timeUsed = 0;
        if (time_file_name != NULL) {
                CPUTime_Start(timer);
                /* call the 180 degree then the 90 degree apply functions to do
                   a full 270 degree rotation */
                map(ourPixmap->pixels, &rotateOneEightyApply, &ourPair);
                ourPair.rotatedPixmap = rotatedPixmap2;
                map(rotatedPixmap, &rotateNinetyApply, &ourPair);
                timeUsed = CPUTime_Stop(timer);
                double timePerPixel = timeUsed / 
                                      (methods->width(rotatedPixmap)
                                       * methods->height(rotatedPixmap));
                FILE *fpointer = fopen(time_file_name, "w");
                fprintf(fpointer, "TOTAL TIME: %.2f\nTIME PER PIXEL: %.2f\n",
                        timeUsed, timePerPixel);
                fclose(fpointer);
        } else {
                map(ourPixmap->pixels, &rotateOneEightyApply, &ourPair);
                ourPair.rotatedPixmap = rotatedPixmap2;
                map(rotatedPixmap, &rotateNinetyApply, &ourPair);
        }

        /* free all allocated memory */
        methods->free(&ourPixmap->pixels);
        methods->free(&rotatedPixmap);
        CPUTime_Free(&timer);

        /* set the member variables to the dimensions of the rotated image,
           then print the rotated binary Ppm file */
        ourPixmap->pixels = rotatedPixmap2;
        ourPixmap->width = height;
        ourPixmap->height = width;
        Pnm_ppmwrite(stdout, ourPixmap);
}



/**********flipHorizontal********
*
* Takes an image and flips it horizontally
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to flip horizontally
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
* Return: nothing
*
* Expects:
*       ourPixmap, methods, and map to not point to NULL
*    
* Notes:
*       May CRE if ourPixmap, methods, or map points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
*    
************************/
void flipHorizontal(Pnm_ppm ourPixmap, A2Methods_T methods,
                  A2Methods_mapfun *map, char *time_file_name)
{
        assert(ourPixmap != NULL && methods != NULL && map != NULL);
        
        /* Gets the member variables for the new "flipped" pixmap */
        int size = methods->size(ourPixmap->pixels);
        int width = methods->width(ourPixmap->pixels);
        int height = methods->height(ourPixmap->pixels);

        /* Create a new pixmap to store the flipped image */
        A2Methods_UArray2 rotatedPixmap = methods->new(width, height, size);
        
        /* Create a Pair that holds the methods and the new pixmap to input
           rotated pixels into */
        struct Pair ourPair;
        ourPair.methods = methods;
        ourPair.rotatedPixmap = rotatedPixmap;
    
        /* if the timer command is called, start the timer right as we start 
           mapping, if the timer command is not called, just start mapping */
        if (time_file_name != NULL) {
                mapTimeHelper(flipHorizontalApply, ourPixmap, methods, map,
                              time_file_name, ourPair, rotatedPixmap);
        } else {
                map(ourPixmap->pixels, & flipHorizontalApply, &ourPair);
        }

        methods->free(&ourPixmap->pixels);
        /* set the member variables to the dimensions of the flipped image,
           then print the flipped binary Ppm file */
        ourPixmap->pixels = rotatedPixmap;
        Pnm_ppmwrite(stdout, ourPixmap);
}


/**********flipHorizontalApply********
*
* The apply function that will flip each pixel horizontally, putting flipped
* pixels into the new flipped pixmap
*
* Parameters:
*      int col:       the curr col of the UArray we're on
*      int row:       the curr row of the UArray we're on
*      A2Methods_UArray2 array:  The 2D array representing the original image
*      void *currPixel:       the curr pixel of the Uarray we're in
*      void *ourStruct:      Struct containing current methods and the new
*                             pixmap we are storing rotated pixels in
* Return: nothing
*
* Expects:
*      ourStruct to not point to NULL
* Notes:
*      May CRE if ourStruct points to NULL
*    
************************/
void flipHorizontalApply(int col, int row, A2Methods_UArray2 array,
                         void *currPixel, void *ourStruct)
{
        assert(ourStruct != NULL);
        /* add the pixel to the inverted index in the flipped pixmap */
        struct Pnm_rgb *curr = currPixel;
        struct Pair *ourPair = ourStruct;
        int width = ourPair->methods->width(array);
        struct Pnm_rgb *dest = ourPair->methods->at(ourPair->rotatedPixmap,
                                                    width-col-1, row);
        *dest = *curr;
}

/**********flipVertical********
*
* Takes an image and flips it vertically
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to flip vertically
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
* Return: nothing
*
* Expects:
*       ourPixmap, methods, and map to not point to NULL
*    
* Notes:
*       May CRE if ourPixmap, methods, or map points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
*    
************************/
void flipVertical(Pnm_ppm ourPixmap, A2Methods_T methods,
                  A2Methods_mapfun *map, char *time_file_name)
{
        assert(ourPixmap != NULL && methods != NULL && map != NULL);
        
        /* Gets the member variables for the new "flipped" pixmap */
        int size = methods->size(ourPixmap->pixels);
        int width = methods->width(ourPixmap->pixels);
        int height = methods->height(ourPixmap->pixels);
        
        /* Create a new pixmap to store the flipped image */
        A2Methods_UArray2 rotatedPixmap = methods->new(width, height, size);


        /* Create a Pair that holds the methods and the new pixmap to input
           rotated pixels into */
        struct Pair ourPair;
        ourPair.methods = methods;
        ourPair.rotatedPixmap = rotatedPixmap;
    
        /* if the timer command is called, start the timer right as we start 
           mapping, if the timer command is not called, just start mapping */
        if (time_file_name != NULL) {
                mapTimeHelper(flipVerticalApply, ourPixmap, methods, map,
                              time_file_name, ourPair, rotatedPixmap);
        } else {
                map(ourPixmap->pixels, & flipVerticalApply, &ourPair);
        }

        methods->free(&ourPixmap->pixels);
        /* set the member variables to the dimensions of the flipped image,
           then print the flipped binary Ppm file */
        ourPixmap->pixels = rotatedPixmap;
        Pnm_ppmwrite(stdout, ourPixmap);
}


/**********flipVerticalApply********
*
* The apply function that will flip each pixel vertically, putting flipped
* pixels into the new flipped pixmap
*
* Parameters:
*      int col:       the curr col of the UArray we're on
*      int row:       the curr row of the UArray we're on
*      A2Methods_UArray2 array:  The 2D array representing the original image
*      void *currPixel:       the curr pixel of the Uarray we're in
*      void *ourStruct:      Struct containing current methods and the new
*                             pixmap we are storing rotated pixels in
* Return: nothing
*
* Expects:
*      ourStruct to not point to NULL
* Notes:
*      May CRE if ourStruct points to NULL
*    
************************/
void flipVerticalApply(int col, int row, A2Methods_UArray2 array,
                       void *currPixel, void *pairStruct)
{
        assert(pairStruct != NULL);
        /* add the pixel to the inverted index in the flipped pixmap */
        struct Pnm_rgb *curr = currPixel;
        struct Pair *ourPair = pairStruct;
        int height = ourPair->methods->height(array);
        struct Pnm_rgb *dest = ourPair->methods->at(ourPair->rotatedPixmap,
                                                    col, height-row-1);
        *dest = *curr;
}

/**********transposeImage********
*
* Takes an image and flips it diagonally
*
* Parameters:
*      Pnm_ppm ourPixmap:       pixMap that we're going to flip vertically
*      A2Methods_T methods:     methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
* Return: nothing
*
* Expects:
*       ourPixmap, methods, and map to not point to NULL
*    
* Notes:
*       May CRE if ourPixmap, methods, or map points to NULL
*       time_file_name can point to NULL, which signals that the time command
*       was not inputted.
*    
************************/
void transposeImage(Pnm_ppm ourPixmap, A2Methods_T methods,
                    A2Methods_mapfun *map, char *time_file_name)
{
        assert(ourPixmap != NULL && methods != NULL && map != NULL);
        
        /* Gets the member variables for the new "flipped" pixmap */
        int size = methods->size(ourPixmap->pixels);
        int width = methods->width(ourPixmap->pixels);
        int height = methods->height(ourPixmap->pixels);
        
        /* Create a new pixmap to store the transposed image for the first 
           horizontal flip */
        A2Methods_UArray2 rotatedPixmap = methods->new(width, height, size);
        
        /* Create a Pair that holds the methods and the new pixmap to input
           rotated pixels into */
        struct Pair ourPair;
        ourPair.methods = methods;
        ourPair.rotatedPixmap = rotatedPixmap;
        
        /* Create a new pixmap to store the transposed image for the vertical 
           flip */
        A2Methods_UArray2 rotatedPixmap2 = methods->new(width, height, size);

        /* if the timer command is called, start the timer right as we start 
           mapping, if the timer command is not called, just start mapping */
        CPUTime_T timer = CPUTime_New();
        double timeUsed = 0;
        if (time_file_name != NULL) {
                CPUTime_Start(timer);
                /* call the flip horiztonal and then flip vertical apply
                   function to transpose the image */
                map(ourPixmap->pixels, &flipHorizontalApply, &ourPair);
                ourPair.rotatedPixmap = rotatedPixmap2;
                map(rotatedPixmap, &flipVerticalApply, &ourPair);
                timeUsed = CPUTime_Stop(timer);

                double timePerPixel = timeUsed / 
                                      (methods->width(rotatedPixmap)
                                       * methods->height(rotatedPixmap));
                FILE *fpointer = fopen(time_file_name, "w");
                fprintf(fpointer, "TOTAL TIME: %.2f\nTIME PER PIXEL: %.2f\n",
                        timeUsed, timePerPixel);
                fclose(fpointer);
        } else {
                map(ourPixmap->pixels, &flipHorizontalApply, &ourPair);
                ourPair.rotatedPixmap = rotatedPixmap2;
                map(rotatedPixmap, &flipVerticalApply, &ourPair);
        }
        
        /* free all allocated data */
        methods->free(&ourPixmap->pixels);
        methods->free(&rotatedPixmap);
        CPUTime_Free(&timer);

        /* set the member variables to the dimensions of the transposed image,
           then print the transposed binary Ppm file */
        ourPixmap->pixels = rotatedPixmap2;
        Pnm_ppmwrite(stdout, ourPixmap);
}

/**********mapTimeHelper********
*
* Takes an apply function and calls it with the specified methods and mapping
* type, recording and printing -time output if command was specified.
*
* Parameters:
*      void *commandApply:      A function pointer to the apply function we 
*                               want to call 
*      Pnm_ppm ourPixmap:       the pixmap we're mapping through
*      A2Methods_T methods :    methods to use when executing commands
*      A2Methods_mapfun *map:   type of mapping function to use when executing 
*                               commands
*      char *time_file_name:    name of the provided time output file
*      struct Pair ourPair:     Struct containing current methods and the new
*                               pixmap we are storing rotated pixels in
*      A2Methods_UArray2 rotatedPixmap: Pixmap to store transformed pixels in
* Return: nothing
*
* Expects: 
*       commandApply to not point to NULL
*       ourPixmap, methods, and map to not point to NULL
*       RotatedPixmap to not point to NULL
* Notes:
*       May CRE if commandApply points to NULL
*       May CRE if ourPixmap, methods, or map points to NULL
*       May CRE if RotatedPixmap points to NULL
*    
************************/
void mapTimeHelper(void (*commandApply)(int col, int row,
                                        A2Methods_UArray2 array, 
                                        void *currPixel, void *pairStruct),
                   Pnm_ppm ourPixmap, A2Methods_T methods, 
                   A2Methods_mapfun *map, char *time_file_name,
                   struct Pair ourPair, A2Methods_UArray2 rotatedPixmap)
{
        assert(commandApply != NULL);
        assert(ourPixmap != NULL && methods != NULL && map != NULL);
        assert(rotatedPixmap != NULL);

        CPUTime_T timer = CPUTime_New();
        double timeUsed = 0;
        CPUTime_Start(timer);
        map(ourPixmap->pixels, commandApply, &ourPair);
        timeUsed = CPUTime_Stop(timer);
        double timePerPixel = timeUsed / 
                              (methods->width(rotatedPixmap)
                               * methods->height(rotatedPixmap));
        FILE *fpointer = fopen(time_file_name, "w");
        fprintf(fpointer, "TOTAL TIME: %.2f\nTIME PER PIXEL: %.2f\n",
               timeUsed, timePerPixel);

        fclose(fpointer);
        CPUTime_Free(&timer);
}
