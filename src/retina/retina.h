/**
 * @file retina This module traverses and displays scanned images.
 */
#ifndef RETINA_H
#define RETINA_H

#include "file_handling.h"

#include <stdbool.h>

/**
 * @param filename An image's relative or absolute path
 * @return Whether the file could be displayed or not
 */
bool see_image(char const filename[static 1]);

/**
 * @param files The current working directory's scanned files
 * @param count The number of files
 * @param default_index The first file to show
 * @param to_sort How to sort the (assumed not pre-sorted) files
 */
void see_images(struct FileInfo* files,
                size_t const count,
                int const default_index,
                enum SortType const to_sort);

#endif
