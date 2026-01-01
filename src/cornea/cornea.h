/**
 * @file cornea This module handles preliminary file scanning and initializing
 * the program to use a given directory.
 */
#ifndef CORNEA_H
#define CORNEA_H

struct FileInfo;

/**
 * @brief Indicates if the startup path is usable for initialization
 */
enum InitStatus
{
    OK_FILE,           ///< Readable file in a readable directory
    OK_FILE_SKIP_SCAN, ///< Readable file in an unreadable directory
    OK_DIR,            ///< Readable and searchable directory with files inside
    BAD_EMPTY_DIR,     ///< Empty directory
    BAD_UNKNOWN_FILE,  ///< Something other than a file (or link) or directory
    BAD_EMPTY_PATH,    ///< Empty path string
    BAD_ERRNO,         ///< Check `errno`
};

/**
 * @return Whether (and how) the given path is usable for program initialization
 */
enum InitStatus eyeball_init_path(char path[static 1]);

/**
 * @brief Initializes the program using the given path, changing the working
 * directory to it (or, if the path is to a file, to that file's parent
 * directory) and returning information about the files found there
 * @param path The path to use
 * @param type The kind of path it is (expected as either `OK_FILE` or `OK_DIR`)
 * @param files_out Used to return information about the file(s) found at the
 * path (WARNING: The caller should NOT free this memory! This module frees this
 * memory at program exit.)
 * @param index_out Used to return a default index into the file array (if the
 * given path is a file path, this is the index to that file's array element;
 * otherwise, this is -1 to signify "no default index")
 * @return The number of files scanned or -1 on an error (in which case `errno`
 * should be checked for more information)
 *
 * Startup time optimization is what this function cares about most, followed by
 * not exposing scanning logic details to the caller. So, instead of allocating
 * and copying data to memory whose lifetime is managed by the caller, this
 * function handles all the allocated memory, sharing it with the caller via an
 * out parameter and freeing it on program exit. This way, filenames can live in
 * `struct dirent`s allocated by `scandir()`, they can be used in structures
 * that have more information than `struct dirent`s (such as modification times)
 * without being copied into those structures, the caller need not deal with
 * `struct dirent`s, and the memory can be managed all in one place (reducing
 * the risk of double frees or use-after-frees).
 */
int use_init_path(char path[static 1],
                  enum InitStatus const type,
                  struct FileInfo** files_out,
                  int* index_out);

#endif
