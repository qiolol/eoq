/**
 * @file file_handling This module defines how file metadata is stored and
 * sorted in the program.
 */
#ifndef FILE_HANDLING_H
#define FILE_HANDLING_H

#include <time.h>
#include <sys/stat.h>

/**
 * @brief Indicates how an array of metadata is sorted
 */
enum SortType
{
    BY_FILENAME,
    BY_DATE_MODIFIED
};

/**
 * @brief A file's relevant metadata
 */
struct FileInfo
{
    char* filename;
    time_t modified;
    ino_t inode;
};

/**
 * @brief Sorts the given files by filename
 *
 * The sort is "ascending ASCIIbetic" but groups together filenames beginning
 * with the same letter (regardless of letter case), like this:
 * ```
 * 0: AA.png
 * 1: aA.png
 * 2: aa.png
 * 3: B.png
 * 4: b.png
 * 5: bb.png
 * 6: C.png
 * 7: ZZZ.png
 * 8: zzz.png
 * ```
 *
 * @param index An optional index into the array which, if not null, asks this
 * function to update it to what the index is after the sort (i.e., to the same
 * element of the array in its post-sort location)
 */
void sort_files_by_filename(struct FileInfo* files,
                            size_t const count,
                            size_t* index);

/**
 * @brief Sorts the given files by modification date
 *
 * The sort is in ascending order of recency (oldest first, newest last).
 *
 * @param index An optional index into the array which, if not null, asks this
 * function to update it to what the index is after the sort (i.e., to the same
 * element of the array in its post-sort location)
 */
void sort_files_by_modified(struct FileInfo* files,
                            size_t const count,
                            size_t* index);

/**
 * @brief Sorts the given files by the given sorting type
 * @param index An optional index into the array which, if not null, asks this
 * function to update it to what the index is after the sort (i.e., to the same
 * element of the array in its post-sort location)
 */
void sort_files(struct FileInfo* files,
                size_t const count,
                size_t* index,
                enum SortType const by);

#endif
