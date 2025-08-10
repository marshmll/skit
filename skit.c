#include <openssl/sha.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define SHA256_STRING_LENGTH 65

#define USAGE(argv) printf("Usage: %s init|add|commit\n", argv[0])

typedef struct Blob
{
    char hash[SHA256_STRING_LENGTH];
    char *data;
} Blob;

typedef struct Commit
{
    char hash[SHA256_STRING_LENGTH];
    char parent[SHA256_STRING_LENGTH];
    char blob[SHA256_STRING_LENGTH];
    char message[1024];
} Commit;

void sha256_string(const char *data, char *buf)
{
    unsigned char hash[SHA256_DIGEST_LENGTH];

    SHA256((unsigned char *)data, strlen(data), hash);

    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++)
    {
        sprintf(buf + (i * 2), "%02x", hash[i]);
    }

    buf[SHA256_STRING_LENGTH - 1] = '\0';
}

int init(const char *path)
{
    int len = strlen(path);

    char root_path[len + sizeof(".skit")];
    strcpy(root_path, path);
    strcat(root_path, ".skit");

    char objects_path[len + sizeof(".skit/objects")];
    strcpy(objects_path, path);
    strcat(objects_path, ".skit/objects");

    char refs_path[len + sizeof(".skit/refs")];
    strcpy(refs_path, path);
    strcat(refs_path, ".skit/refs");

    char head_path[len + sizeof(".skit/HEAD")];
    strcpy(head_path, path);
    strcat(head_path, ".skit/HEAD");

    if (mkdir(root_path, 0755) != 0)
    {
        fprintf(stderr, "Failed to initialize skit repository\n");
        return 1;
    }

    if (mkdir(objects_path, 0755) != 0)
    {
        fprintf(stderr, "Failed to initialize skit repository\n");
        return 1;
    }

    if (mkdir(refs_path, 0755) != 0)
    {
        fprintf(stderr, "Failed to initialize skit repository\n");
        return 1;
    }

    FILE *head = fopen(head_path, "w");

    if (head == NULL)
    {
        fprintf(stderr, "Failed to initialize skit repository\n");
        return 1;
    }

    fprintf(head, "ref: refs/heads/master\n");
    fclose(head);

    return 0;
}

int add(const char *path)
{
    FILE *f = fopen(path, "r");

    if (f == NULL)
    {
        fprintf(stderr, "Failed to add file(s): Failed to open file %s.\n", path);
        return 1;
    }

    fseek(f, 0, SEEK_END);
    long f_size = ftell(f);
    rewind(f);

    char *buf = (char *)calloc(1, f_size);

    if (buf == NULL)
    {
        if (f == NULL)
        {
            fprintf(stderr, "Failed to add file(s): Failed to allocate memory.\n");
            return 1;
        }
    }

    size_t bytes_read = fread(buf, 1, f_size, f);

    if (bytes_read != f_size)
    {
        fprintf(stderr, "Failed to add file(s): Failed to read file %s.\n", path);
        fclose(f);
        return 1;
    }

    buf[f_size] = '\0';
    fclose(f);

    char hash[SHA256_STRING_LENGTH];
    sha256_string(buf, hash);

    char obj_path[sizeof(".skit/objects/") + SHA256_STRING_LENGTH] = ".skit/objects/";
    strcat(obj_path, hash);

    FILE *obj_f = fopen(obj_path, "w");

    if (obj_f == NULL)
    {
        fprintf(stderr, "Failed to add file(s): Cannot open object file.\n");
        return 1;
    }

    if (fwrite(buf, bytes_read, 1, obj_f) == 0)
    {
        fprintf(stderr, "Failed to add file(s): Failed to write object file.\n");
        fclose(obj_f);
        return 1;
    }

    fclose(obj_f);
    free(buf);

    printf("Added file \"%s\" with hash %s\n", path, hash);

    return 0;
}

int main(int argc, char **argv)
{
    int err = 1;

    if (argc == 1)
    {
        USAGE(argv);
        return err;
    }

    if (strcmp(argv[1], "init") == 0)
    {
        err = init("./");
    }

    struct stat sb;
    if (!(stat(".skit", &sb) == 0 && S_ISDIR(sb.st_mode)))
    {
        fprintf(stderr, "Fatal error: Not a skit project.\n");
        return 1;
    }

    else if (strcmp(argv[1], "add") == 0)
    {
        if (argc < 3)
        {
            USAGE(argv);
            return err;
        }

        err = add(argv[2]);
    }

    return err;
}