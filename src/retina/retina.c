#include "retina.h"

#include <stdio.h>

bool see_image(char const filename[static 1])
{
    FILE* image = fopen(filename, "rb");

    if (!image)
    {
        fprintf(stderr, "Failed to open and display: \"%s\"\n", filename);
        return false;
    }

    fclose(image);

    return true;
}

/**
 * @brief Just prints the file list in all the different sorting methods
 */
static void debug_preamble(struct FileInfo* files,
                           size_t const count,
                           size_t const default_index)
{
    puts("(`[[]]`s indicate the default index.)");
    printf("I see %ld files (unsorted):\n", count);
    for (size_t i = 0; i < count; ++i)
    {
        if (see_image((files + i)->filename))
        {
            if (i == default_index)
            {
                printf("[[%ld]]: ", i);
            }
            else
            {
                printf("    %ld: ", i);
            }
            printf("%s\n", (files + i)->filename);
        }
    }

    size_t index = 0;
    if (default_index > 0)
    {
        index = default_index;
    }

    printf("\nSorted by filename:\n");
    sort_files_by_filename(files, count, &index);
    for (size_t i = 0; i < count; ++i)
    {
        if (see_image((files + i)->filename))
        {
            if (i == index)
            {
                printf("[[%ld]]: ", i);
            }
            else
            {
                printf("    %ld: ", i);
            }
            printf("%s\n", (files + i)->filename);
        }
    }

    printf("\nSorted by date modified:\n");
    sort_files_by_modified(files, count, &index);
    for (size_t i = 0; i < count; ++i)
    {
        if (see_image((files + i)->filename))
        {
            if (i == index)
            {
                printf("[[%ld]]: ", i);
            }
            else
            {
                printf("    %ld: ", i);
            }
            printf("%s\n", (files + i)->filename);
        }
    }
}

void see_images(struct FileInfo* files,
                size_t const count,
                int const default_index,
                enum SortType const to_sort)
{
    // Traverse and "display" files.
    enum SortType sorting_by = to_sort;
    size_t index = 0;
    if (default_index > 0)
    {
        index = default_index; // If we have a default index, use it.
    }

    debug_preamble(files, count, index);
    sort_files(files, count, &index, to_sort); // Sort by default sort type

    char input = '\0';
    char const QUIT = 'q';
    char const NEXT = '.';
    char const PREV = ',';
    char const SWITCH_SORT = '/';

    // Offer prototype controls.
    puts("\n== TEXT CONTROL INTERFACE READY =====================");
    printf("== Next: %c    Prev: %c    Switch sort: %c    Quit: %c ==\n",
                     NEXT,       PREV,          SWITCH_SORT,     QUIT);
    printf("=====================================================\n\n");
    while (input != QUIT)
    {
        // "Display" the file at current index.
        if (see_image((files + index)->filename))
        {
            printf("%lu: %s\n", index, (files + index)->filename);
        }

        input = getchar();
        /*
         * Punching in a char and pressing Enter will fill the buffer with
         * the char and the '\n' char from the Enter, consuming two iterations
         * of the loop. We want to ignore the '\n'.
         */
        if (input == NEXT)
        {
            index += 1;
            index %= count; // Wrap around to first element
        }
        else if (input == PREV)
        {
            if (index == 0)
            {
                index = count - 1; // Wrap around to last element
            }
            else
            {
                index -= 1;
            }
        }
        else if (input == SWITCH_SORT)
        {
            if (sorting_by == BY_FILENAME)
            {
                sorting_by = BY_DATE_MODIFIED;
                puts("Now sorting by DATE MODIFIED.");
            }
            else if (sorting_by == BY_DATE_MODIFIED)
            {
                sorting_by = BY_FILENAME;
                puts("Now sorting by FILENAME.");
            }

            sort_files(files, count, &index, sorting_by);
        }
    }
}
