#include "file_handling.h"

#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <ctype.h>

/**
 * @brief Compares filenames case sensitively
 *
 * This can be used to sort by filename in ascending ASCIIbetical order:
 * ```
 * 0. A
 * 1. B
 * 2. BA
 * 3. Ba
 * 4. a
 * 5. aaa
 * 6. b
 * ```
 */
static int filename_comparator(void const* a, void const* b)
{
    assert(a);
    assert(b);

    char const* a_filename = ((struct FileInfo const*) a)->filename;
    char const* b_filename = ((struct FileInfo const*) b)->filename;

    return strcmp(a_filename, b_filename);
}

/**
 * @brief Writes an ALL-CAPS copy of a filename to the given destination
 * @param filename The filename
 * @param upper_copy The destination in which to store the ALL-CAPS copy
 */
static void uppercase_filename(const char* filename, char* upper_copy)
{
    assert(filename);
    assert(upper_copy);

    while (*filename != '\0')
    {
        *upper_copy = toupper(*filename);
        ++upper_copy;
        ++filename;
    }
    *upper_copy = '\0';
}

/**
 * @brief Compares filenames, ignoring letter case
 *
 * This can be used to sort by filename in case-insensitive ascending
 * ASCIIbetical order:
 * ```
 * 0. A
 * 1. a
 * 2. aaa
 * 3. b  // *
 * 4. B  // *
 * 5. BA // †
 * 6. Ba // †
 * ```
 *
 * Since letter case is ignored, the order produced can vary depending on the
 * input order. For example, the entries marked with `*` might be in the order
 * shown or in the opposite order (#4 before #3). Ditto for the entries marked
 * with `†`.
 */
static int filename_caseless_comparator(void const* a, void const* b)
{
    assert(a);
    assert(b);

    char const* a_filename = ((struct FileInfo const*) a)->filename;
    char const* b_filename = ((struct FileInfo const*) b)->filename;
    char a_uppercase[strlen(a_filename) + 1];
    char b_uppercase[strlen(b_filename) + 1];

    uppercase_filename(a_filename, a_uppercase);
    uppercase_filename(b_filename, b_uppercase);

    return strcmp(a_uppercase, b_uppercase);
}

void sort_files_by_filename(struct FileInfo* files,
                            size_t const count,
                            size_t* index)
{
    assert(files);
    assert(count);

    ino_t track_inode = 0;
    if (index)
    {
        // If asked to update the given index, track the file at the index.
        track_inode = files[*index].inode;
    }

    /*
     * First, sort the whole set by filename ASCIIbetically, ignoring letter
     * case.
     *
     * This agglomerates all filenames starting with the same letter, regardless
     * of case, like this:
     * ```
     * 0. aA.png
     * 1. aa.png
     * 2. AA.png
     * 3. B.png
     * 4. b.png
     * 5. bb.png
     * 6. C.png
     * 7. ZZZ.png
     * 8. zzz.png
     * ```
     */
    qsort(files, count, sizeof(struct FileInfo), filename_caseless_comparator);

    /*
     * Then sort every subset of contiguous structs with same-length filenames
     * ASCIIbetically, NOT ignoring case.
     *
     * This eliminates variances in the order of agglomerated subsets caused by
     * ignoring case above. E.g., a subset may be ordered like this:
     * ```
     * 0. aA.png
     * 1. aa.png
     * 2. AA.png
     * ```
     *
     * Since letter case was ignored, all three filenames were considered equal,
     * and they can be in any order. Sorting the subset without ignoring case
     * eliminates the variance by imposing ASCIIbetic order:
     * ```
     * 0. AA.png
     * 1. aA.png
     * 2. aa.png
     * ```
     */
    struct FileInfo* subset_start = files;
    struct FileInfo* subset_end = subset_start;
    struct FileInfo* set_end = files + count;

    while (subset_end != set_end)
    {
        size_t const start_elt_len = strlen(subset_start->filename);
        size_t next_elt_len = start_elt_len;
        size_t subset_size = 0;

        // Count the number of elements in the current subset.
        while (next_elt_len == start_elt_len)
        {
            ++subset_end;
            ++subset_size;

            if (subset_end == set_end)
            {
                break; // This is the final subset.
            }
            else
            {
                next_elt_len = strlen(subset_end->filename);
            }
        }

        // Sort the current subset.
        qsort(subset_start,
              subset_size,
              sizeof(struct FileInfo),
              filename_comparator);

        // Proceed to the next subset.
        subset_start = subset_end;
    }
    /*
     * At the end, filenames that start with the same letter are grouped
     * together and sorted ASCIIbetically without variance:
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
     */

    if (index)
    {
        // Update the index to where the tracked file is now.
        for (size_t i = 0; i < count; ++i)
        {
            if (files[i].inode == track_inode)
            {
                *index = i;
                return;
            }
        }
    }
}

/**
 * @brief A sort comparator that compares metadata structs by modified date
 *
 * This can be used to sort in ascending date order:
 * ```
 * 0. Thu Jan  1 00:00:00 1970
 * 1. Tue Sep 17 17:17:50 1991
 * 2. Sat Dec 19 10:41:51 2020
 * 3. Thu May 12 22:10:48 2022
 * ```
 *
 * @return Less than 0 if the first date is newer than the second; 0 if the
 * dates are equivalent; greater than 0 if the first date is the oldest
 */
static int date_comparator(void const* a, void const* b)
{
    assert(a);
    assert(b);

    time_t const a_date = ((struct FileInfo const*) a)->modified;
    time_t const b_date = ((struct FileInfo const*) b)->modified;

    return a_date - b_date;
}

void sort_files_by_modified(struct FileInfo* files,
                            size_t const count,
                            size_t* index)
{
    assert(files);
    assert(count);

    ino_t track_inode = 0;
    if (index)
    {
        track_inode = files[*index].inode;
    }

    qsort(files, count, sizeof(struct FileInfo), date_comparator);

    if (index)
    {
        for (size_t i = 0; i < count; ++i)
        {
            if (files[i].inode == track_inode)
            {
                *index = i;
                return;
            }
        }
    }
}

void sort_files(struct FileInfo* files,
                size_t const count,
                size_t* index,
                enum SortType const by)
{
    switch (by)
    {
        case BY_FILENAME:
            sort_files_by_filename(files, count, index);
            break;
        case BY_DATE_MODIFIED:
            sort_files_by_modified(files, count, index);
            break;
    };
}
