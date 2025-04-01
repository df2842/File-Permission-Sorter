#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <sys/wait.h>
#include <unistd.h>
#include <limits.h>
#include <string.h>

int main(int argc, char **argv)
{
    int pfind_to_sort[2], sort_to_spfind[2];

    if (pipe(pfind_to_sort) < 0)
    {
        fprintf(stderr, "Error: pipe() failed. %s.\n", strerror(errno));
        return EXIT_FAILURE;
    }
    if (pipe(sort_to_spfind) < 0)
    {
        fprintf(stderr, "Error: pipe() failed. %s.\n", strerror(errno));
        return EXIT_FAILURE;
    }

    pid_t pid_pfind;
    if ((pid_pfind = fork()) < 0)
    {
        fprintf(stderr, "Error: fork() failed. %s.\n", strerror(errno));
        return EXIT_FAILURE;
    }
    else if (pid_pfind == 0)
    {
        dup2(pfind_to_sort[1], STDOUT_FILENO);

        close(pfind_to_sort[0]);
        close(pfind_to_sort[1]);
        close(sort_to_spfind[0]);
        close(sort_to_spfind[1]);

        if (execv("./pfind", argv) < 0)
        {
            fprintf(stderr, "Error: pfind failed.\n");
            return EXIT_FAILURE;
        }
    }

    pid_t pid_sort;
    if ((pid_sort = fork()) < 0)
    {
        fprintf(stderr, "Error: fork() failed. %s.\n", strerror(errno));
        return EXIT_FAILURE;
    }
    else if (pid_sort == 0)
    {
        dup2(pfind_to_sort[0], STDIN_FILENO);
        dup2(sort_to_spfind[1], STDOUT_FILENO);

        close(pfind_to_sort[0]);
        close(pfind_to_sort[1]);
        close(sort_to_spfind[0]);
        close(sort_to_spfind[1]);

        if (execlp("sort", "sort", NULL) < 0)
        {
            fprintf(stderr, "Error: sort failed.\n");
            return EXIT_FAILURE;
        }
    }

    close(pfind_to_sort[0]);
    close(pfind_to_sort[1]);
    close(sort_to_spfind[1]);

    char buffer[PATH_MAX + 1];
    char *read_ptr = buffer;
    int matches = 0;
    int is_usage_msg = 0;
    ssize_t count;
    while ((count = read(sort_to_spfind[0], read_ptr, 1)) != 0)
    {
        if (count < 0)
        {
            fprintf(stderr, "Error: read() failed. %s.\n", strerror(errno));
            return EXIT_FAILURE;
        }

        if (*read_ptr++ == '\n')
        {
            if (matches == 0)
            {
                *read_ptr = '\0';
                if (strcmp(buffer, "Usage: ./spfind -d <directory> -p <permissions string> [-h]\n") == 0)
                {
                    is_usage_msg = 1;
                }
            }

            if (write(STDOUT_FILENO, buffer, read_ptr - buffer) < 0)
            {
                fprintf(stderr, "Error: write() failed. %s.\n", strerror(errno));
                return EXIT_FAILURE;
            }

            read_ptr = buffer;
            matches++;
        }
    }

    close(sort_to_spfind[0]);

    int status;
    waitpid(pid_pfind, &status, 0);
    wait(NULL);

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0 && is_usage_msg == 0)
    {
        printf("Total matches: %d\n", matches);
    }

    return EXIT_SUCCESS;
}