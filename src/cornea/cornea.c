#include "cornea.h"
#include "file_handling.h"

#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>
#include <errno.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <string.h>

#define PATH_SEP '/'

/**
 * @brief The number of files in the initialization directory
 */
static int g_count = 0;

/**
 * @brief The raw file entries scanned from the initialization directory
 */
static struct dirent** g_entries = NULL;

/**
 * @brief The file information reportable back to the caller
 */
static struct FileInfo* g_files = NULL;

/**
 * @brief Frees this module's initialized memory before program exit
 *
 * This is so that memory leaks won't be reported for this module's globals (and
 * possibly hide other, unintentional memory leaks).
 */
static void cleanup(void)
{
    for (int i = 0; i < g_count; ++i)
    {
        free(g_entries[i]);
    }
    free(g_entries);

    free(g_files);
}

/**
 * @brief Checks if we can initialize with the file at the given path
 */
static enum InitStatus eyeball_init_file(char path[static 1])
{
    errno = 0;
    if (access(path, R_OK))
    {
        // The file isn't readable OR its parent directory isn't executable.
        return BAD_ERRNO;
    }

    /*
     * So far, the file is readable, and its parent directory is executable
     * ("searchable" -- otherwise, we wouldn't be able to "search" it to query
     * the file's read permission via `access()` above).
     *
     * The only (weird) question now is: is its parent directory readable? (I
     * said it was weird.) Without read permission on a directory, you can still
     * `stat()` and open and read a file in that directory as long as you
     * already know its filename, as with `path`, and provided you have
     * execution ("search") permission on that directory. Read permission only
     * controls whether you can see the filenames of stuff in that directory (to
     * discover files you don't already know about). Doing anything with any of
     * those filenames, like `path`, is controlled by the execute permission of
     * the directory.
     *
     * So, if we don't have read permission for the parent directory of `path`,
     * we won't be able to index any of the `path` file's siblings. We'll only
     * be able to read and display the `path` file and nothing else in this
     * program session. That's "fine"; it's a supportable scenario, albeit a
     * weird one. It's worth knowing when we're in this scenario to tell code
     * downstream to not bother indexing the `path` file's siblings.
     */
    char const* parent_dir = path;
    char* file_sep = strrchr(path, PATH_SEP);
    if (file_sep)
    {
        // Temporarily make the file path into the file's parent directory path.
        *file_sep = '\0';
    }
    else
    {
        /*
         * If there's no path separators, we got a relative path to a file in
         * the current directory, meaning the parent directory is ".".
         */
        parent_dir = ".";
    }

    enum InitStatus ret = OK_FILE;

    errno = 0;
    if (access(parent_dir, R_OK))
    {
        // The file's directory is not scannable; we can ONLY access THIS file.
        ret = OK_FILE_SKIP_SCAN;
    }

    if (file_sep)
    {
        *file_sep = PATH_SEP; // Restore the original path.
    }

    return ret;
}

/**
 * @brief Checks if we can initialize with the directory at the given path
 */
static enum InitStatus eyeball_init_dir(char const path[static 1])
{
    /*
     * The directory must be readable AND executable ("searchable"). With only
     * read permission, the program will only be able to see that it contains
     * some files. Without execute permission, it won't be able to actually open
     * any of those files (or even read their individual permissons).
     */
    errno = 0;
    if (access(path, R_OK) || access(path, X_OK))
    {
        return BAD_ERRNO;
    }

    // Is the directory empty?
    DIR* d = opendir(path);

    if (!d)
    {
        return BAD_ERRNO;
    }

    bool empty = true;

    struct dirent* e = NULL;
    while ((e = readdir(d)))
    {
        if (e->d_type == DT_REG)
        {
            empty = false;
            break;
        }
    }
    closedir(d);
    if (empty)
    {
        return BAD_EMPTY_DIR;
    }

    return OK_DIR;
}

enum InitStatus eyeball_init_path(char path[static 1])
{
    if (strlen(path) == 0)
    {
        return BAD_EMPTY_PATH;
    }

    struct stat info;
    errno = 0;
    if (stat(path, &info))
    {
        // File doesn't exist or its parent directory isn't executable
        return BAD_ERRNO;
    }

    if (S_ISREG(info.st_mode))
    {
        return eyeball_init_file(path);
    }
    else if (S_ISDIR(info.st_mode))
    {
        return eyeball_init_dir(path);
    }

    return BAD_UNKNOWN_FILE; // Not a file (or link) or a directory
}

/**
 * @brief A `scandir()` selector to weed out unusable files
 * @return 1 if the given entry represents a usable file; 0 otherwise
 */
static int usable_file(struct dirent const* e)
{
    assert(e);

    struct stat info;
    if (stat(e->d_name, &info))
    {
        return 0; // Attributes unreadable (e.g., bad link)
    }
    if (!S_ISREG(info.st_mode))
    {
        return 0; // Not a file
    }
    if (access(e->d_name, R_OK))
    {
        return 0; // Unreadable file
    }

    return 1;
}

int use_init_path(char path[static 1],
                  enum InitStatus const type,
                  struct FileInfo** files_out,
                  int* index_out)
{
    assert(path);
    assert(type == OK_FILE || type == OK_DIR);
    assert(index_out);

    assert(g_count == 0);
    assert(g_entries == NULL);
    assert(g_files == NULL);
    assert(atexit(cleanup) == 0); // Auto-free module memory on program exit

    char const* init_dir = path;
    char* file_sep = NULL;

    if (type == OK_FILE)
    {
        // The path is to a file; set it to the file's parent directory.
        file_sep = strrchr(path, PATH_SEP);
        if (file_sep)
        {
            // Temporarily set the file path to the file's parent directory.
            *file_sep = '\0';
        }
        else
        {
            // If there's no path separators, we got a path to a file in "./".
            init_dir = "./";
        }
    }

    // Change the program's working directory to the given path.
    errno = 0;
    if (chdir(init_dir))
    {
        return -1;
    }

    if (type == OK_FILE && file_sep)
    {
        *file_sep = PATH_SEP; // Restore file path
    }

    // Since the path is now the current directory, simply scan `.`.
    errno = 0;
    g_count = scandir(".", &g_entries, usable_file, NULL);
    if (g_count < 1)
    {
        return -1;
    }

    // Allocate the file info for the caller.
    errno = 0;
    g_files = malloc(g_count * sizeof(struct FileInfo));
    if (!g_files)
    {
        errno = ENOMEM;
        return -1;
    }

    char* filename = NULL;
    struct stat info;
    for (int i = 0; i < g_count; ++i)
    {
        filename = g_entries[i]->d_name;
        stat(filename, &info);

        (g_files + i)->filename = filename;
        (g_files + i)->modified = info.st_mtime;
        (g_files + i)->inode = info.st_ino;

        if (type == OK_FILE)
        {
            // The path was a file path; is the current file THAT file?
            char const* filename_in_path = NULL;

            if (file_sep)
            {
                // The path had a separator before the filename.
                filename_in_path = file_sep + 1;
            }
            else
            {
                // The path was JUST the filename.
                filename_in_path = path;
            }
            // Mark the current index as the one of the file in the path.
            if (strcmp(filename, filename_in_path) == 0)
            {
                *index_out = i;
            }
        }
    }

    *files_out = g_files; // Share the scanned files with the caller.
    if (type == OK_DIR)
    {
        // If the path was a directory path, there is no default index.
        *index_out = -1;
    }

    return g_count;
}
