#include "file_handling.h"
#include "cornea.h"
#include "retina.h"

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

const char* g_app_name = NULL;

/**
 * @brief Prints the program's command line usage
 */
static void print_usage()
{
    printf("Usage: %s <image_or_directory>\n", g_app_name);
}

int main(int argc, char** argv)
{
    g_app_name = argv[0];

    if (argc != 2) // TODO Once GUI'd up, replace this with a splash screen?
    {
        print_usage();

        return EXIT_FAILURE;
    }

    char* init_path = argv[1];
    enum InitStatus const looks_like = eyeball_init_path(init_path);

    if (looks_like != OK_FILE &&
        looks_like != OK_FILE_SKIP_SCAN &&
        looks_like != OK_DIR)
    {
        fprintf(stderr, "%s INIT ERROR: ", g_app_name);
        if (looks_like == BAD_EMPTY_PATH)
        {
            fprintf(stderr, "No path given!\n");
        }
        else if (looks_like == BAD_EMPTY_DIR)
        {
            fprintf(stderr, "There's nothing in this folder!\n");
        }
        else if (looks_like == BAD_UNKNOWN_FILE)
        {
            fprintf(stderr, "I don't know what I'm looking at!\n");
        }
        else if (looks_like == BAD_ERRNO)
        {
            perror(NULL);
        }
        else
        {
            assert(false); // Unaccounted status!
        }

        return EXIT_FAILURE;
    }

    if (looks_like == OK_FILE_SKIP_SCAN)
    {
        printf("%s \"%s\" OK_FILE_SKIP_SCAN\n", g_app_name, init_path);
        see_image(init_path);
    }
    else if (looks_like == OK_FILE ||
             looks_like == OK_DIR)
    {
        enum SortType default_sort = BY_DATE_MODIFIED;
        struct FileInfo* files = NULL;
        int curr_index = -1;
        int count = use_init_path(init_path, looks_like, &files, &curr_index);
        if (count < 1)
        {
            fprintf(stderr, "%s SCAN ERROR: ", g_app_name);
            perror(NULL);

            return EXIT_FAILURE;
        }

        see_images(files, count, curr_index, default_sort);
    }

    return EXIT_SUCCESS;
}
