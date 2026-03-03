#ifndef MAZE_H
#define MAZE_H

#include <inttypes.h>

#define left   ( 0x1 << 1 )
#define right  ( 0x1 << 2 )
#define up     ( 0x1 << 3 )
#define down   ( 0x1 << 4 )

#define tmark  ( 0x1 << 5 )
#define mark   ( 0x1 << 6 )

typedef struct Maze Maze;

struct Maze
{
    /* Number of squares per row/column. */
    uint32_t edgeLen;

    /* Total number of squares in the grid. */
    uint32_t size;

    /* Start coordinate for the path search. */
    uint32_t startX;
    uint32_t startY;

    /* End coordinate for the path search. */
    uint32_t endX;
    uint32_t endY;

    /* Pointer to a dynamically allocated grid (one byte per cell).
     * Cells store bitflags for open directions (left,right,up,down)
     * and optional marks used by the solver. Access cell (x,y) as
     * maze[y*edgeLen + x].
     */
    char* maze;
};

/* Render the maze to stdout. */
void mazePlot( const struct Maze* maze );

/* Find a path from start to end and mark it using the `mark` flag.
 * The implementation may use auxiliary marks (e.g. `tmark`) to
 * track visited cells. */
void mazeSolve( struct Maze* maze );

#endif

