#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "maze.h"
#include <stdbool.h>

/* Depth-first search helper that attempts to find a path from (x,y)
 * to the maze's end coordinates. Marks visited cells with `tmark`
 * and marks the final path with `mark`. Returns true if a path
 * to the end is found (and marks the path), otherwise false.
 */
static bool dfs_maze(struct Maze* maze, uint32_t x, uint32_t y)
{
    int edge = maze->edgeLen;
    int index = y * edge + x;

    /* If this is the goal cell, mark it as part of the path. */
    if (x == maze->endX && y == maze->endY) {
        maze->maze[index] |= mark;
        return true;
    }

    /* Mark this cell as temporarily visited to avoid cycles. */
    maze->maze[index] |= tmark;

    /* Directions: (dx,dy) pairs and their corresponding bit flags.
     * Order: right, left, up, down. */
    int dx[4] = {1, -1, 0, 0};
    int dy[4] = {0, 0, -1, 1};
    int direction_bit[4] = {right, left, up, down};

    for (int i = 0; i < 4; i++) {
        int nx = x + dx[i];
        int ny = y + dy[i];
        int dirbit = direction_bit[i];

        /* Skip out-of-bounds neighbors. */
        if (nx < 0 || nx >= edge || ny < 0 || ny >= edge) {
            continue;
        }

        /* Skip if there is a wall in this direction. */
        if (!(maze->maze[index] & dirbit)) {
            continue;
        }

        int nindex = ny * edge + nx;

        /* Skip already visited cells. */
        if (maze->maze[nindex] & tmark) {
            continue;
        }

        /* Recurse: if neighbor leads to the goal, mark this cell
         * as part of the successful path and return true. */
        if (dfs_maze(maze, nx, ny)) {
            maze->maze[index] |= mark;
            return true;
        }
    }

    /* Backtrack: unmark temporary visit flag and report failure. */
    maze->maze[index] &= ~tmark;
    return false;
}


void mazeSolve(struct Maze* maze)
{
    /* Validate input. */
    if (!maze) {
        fprintf(stderr, "Ugyldig input maze");
        return;
    }

    /* Run DFS to find and mark a path. If found, print the maze. */
    if (dfs_maze(maze, maze->startX, maze->startY)) {
        mazePlot(maze);
    } else {
        fprintf(stderr, "Fant ingen løsning");
    }
}







