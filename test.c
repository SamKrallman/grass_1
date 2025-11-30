#include <stdio.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include "globals.h"
#include <grass/glocale.h>

void write_map(struct Cell_head *cellhd, char *name, char *mapset, char *dest)
{
    int fd_to, fd_from, row, nrows, ncols;
    CELL *buf;
    char coldir[512];
    struct stat statdir;

    G_set_window(cellhd);

    fd_from = Rast_open_old(name, mapset);
    if (fd_from < 0)
        G_fatal_error(_("Error reading raster map <%s> in mapset <%s>"), name,
                      mapset);

    fd_to = Rast_open_c_new(dest);
    if (fd_to < 0)
        G_fatal_error(_("Error writing raster map <%s> in mapset <%s>"), dest,
                      G_mapset());

    buf = Rast_allocate_buf(CELL_TYPE);

    ncols = Rast_window_cols();
    nrows = Rast_window_rows();

    for (row = 0; row < nrows; row++) {
        Rast_get_row(fd_from, buf, row, CELL_TYPE);
        Rast_put_row(fd_to, buf, CELL_TYPE);
    }

    /* memory cleanup */
    G_free(buf);
    Rast_close(fd_to);
    Rast_close(fd_from);

    /* Check for colormap file */
    if ((mapset = G_find_file("colr", name, mapset)) != NULL) {

        const char *lp = G_location_path();
        const char *lm = G_mapset();

        /* Construct color directory path */
        snprintf(coldir, sizeof(coldir), "%s/%s/colr", lp, lm);

        /* Safely create directory if it does not exist */
        if (mkdir(coldir, 0755) == -1 && errno != EEXIST) {
            G_fatal_error("Could not create directory %s: %s", coldir, strerror(errno));
        }

        /* Safe file copy */
        char src_file[512], dst_file[512];
        snprintf(src_file, sizeof(src_file), "%s/%s/colr/%s", lp, mapset, name);
        snprintf(dst_file, sizeof(dst_file), "%s/%s/colr/%s", lp, lm, dest);

        FILE *src = fopen(src_file, "rb");
        if (!src)
            G_fatal_error("Cannot open source file %s: %s", src_file, strerror(errno));

        FILE *dst = fopen(dst_file, "wb");
        if (!dst) {
            fclose(src);
            G_fatal_error("Cannot open destination file %s: %s", dst_file, strerror(errno));
        }

        char buffer[4096];
        size_t n;
        while ((n = fread(buffer, 1, sizeof(buffer), src)) > 0) {
            if (fwrite(buffer, 1, n, dst) != n) {
                fclose(src);
                fclose(dst);
                G_fatal_error("Error writing to %s", dst_file);
            }
        }

        fclose(src);
        fclose(dst);
    }
}
