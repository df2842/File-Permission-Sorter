#include <stdlib.h>
#include <stdio.h>
#include <getopt.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <dirent.h>
#include <sys/stat.h>

char perm_chars[] = {'r', 'w', 'x'};
int perms_bits[] = {S_IRUSR, S_IWUSR, S_IXUSR, S_IRGRP, S_IWGRP, S_IXGRP, S_IROTH, S_IWOTH, S_IXOTH};

void pfind(char *path, char *target_perms)
{
    DIR *dir;
    if ((dir = opendir(path)) == NULL)
    {
        fprintf(stderr, "Error: Cannot open directory '%s'. %s.\n", path, strerror(errno));
        return;
    }

    size_t pathlen = strlen(path);
    if (strcmp(path, "/") != 0)
    {
        path[pathlen++] = '/';
        path[pathlen] = '\0';
    }

    struct dirent *entry;
    struct stat statbuf;
    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        strncpy(path + pathlen, entry->d_name, PATH_MAX - pathlen);
        if (lstat(path, &statbuf) < 0)
        {
            fprintf(stderr, "Error: Cannot stat '%s'. %s.\n", path, strerror(errno));
            continue;
        }

        char perms[10];
        for (int i = 0; i < 9; i += 3)
        {
            perms[i] = statbuf.st_mode & perms_bits[i] ? 'r' : '-';
            perms[i + 1] = statbuf.st_mode & perms_bits[i + 1] ? 'w' : '-';
            perms[i + 2] = statbuf.st_mode & perms_bits[i + 2] ? 'x' : '-';
        }
        perms[9] = '\0';

        if (strcmp(perms, target_perms) == 0)
        {
            printf("%s\n", path);
        }

        if (S_ISDIR(statbuf.st_mode))
        {
            pfind(path, target_perms);
        }
    }

    closedir(dir);
}

int main(int argc, char **argv)
{
    char *directory = NULL;
    char *perms = NULL;
    int c;

    opterr = 0;
    while ((c = getopt(argc, argv, "d:p:h")) != -1)
    {
        switch (c)
        {
            case 'd':
                directory = optarg;
                break;
            case 'p':
                perms = optarg;
                break;
            case 'h':
                printf("Usage: %s -d <directory> -p <permissions string> [-h]\n", argv[0]);
                return EXIT_SUCCESS;
            case '?':
                fprintf(stderr, "Error: Unknown option '-%c' received.\n", optopt);
                return EXIT_FAILURE;
            default:
                return EXIT_FAILURE;
        }
    }

    if (optind == 1)
    {
        printf("Usage: %s -d <directory> -p <permissions string> [-h]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (!directory)
    {
        fprintf(stderr, "Error: Required argument -d <directory> not found.\n");
        return EXIT_FAILURE;
    }
    if (!perms)
    {
        fprintf(stderr, "Error: Required argument -p <permissions string> not found.\n");
        return EXIT_FAILURE;
    }

    if (strlen(perms) != 9)
    {
        fprintf(stderr, "Error: Permissions string '%s' is invalid.\n", perms);
        return EXIT_FAILURE;
    }
    for (int i = 0; i < 3; i++)
    {
        for (int j = i; j < 9; j += 3)
        {
            if (perms[j] != perm_chars[i] && perms[j] != '-')
            {
                fprintf(stderr, "Error: Permissions string '%s' is invalid.\n", perms);
                return EXIT_FAILURE;
            }
        }
    }

    char path[PATH_MAX + 1];
    if (!realpath(directory, path))
    {
        fprintf(stderr, "Error: Cannot stat '%s'. %s.\n", directory, strerror(errno));
        return EXIT_FAILURE;
    }
    pfind(path, perms);

    return EXIT_SUCCESS;
}