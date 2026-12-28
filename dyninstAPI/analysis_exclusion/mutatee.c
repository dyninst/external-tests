/* One mutatee, three modes:
 *   (none)  print and exit promptly          -- create, rewrite
 *   wait    print and stay alive             -- attach
 *   dlopen  wait for dlopen.go, then dlopen  -- dlopen
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>

extern int toc_marker(void);
extern int toc_get(void);


int main(int argc, char **argv)
{
    const char *mode = (argc > 1) ? argv[1] : "run";
    printf("    mutatee: marker=%d get=%#x\n", toc_marker(), (unsigned)toc_get());
    fflush(stdout);

    if (!strcmp(mode, "dlopen"))  {
        /* The mutator creates dlopen.go once it has attached, so the
         * plugins are loaded after the attach however long it takes.
         * Give up waiting after 60 s. */
        for (int i = 0; i < 6000 && access("dlopen.go", F_OK) != 0; i++)
            usleep(10000);
        void *a = dlopen("./libplugA.so", RTLD_NOW);
        void *b = dlopen("./libplugB.so", RTLD_NOW);
        printf("    mutatee: dlopen A=%s B=%s\n", a?"ok":"fail", b?"ok":"fail");
        fflush(stdout);
    }
    if (!strcmp(mode, "wait") || !strcmp(mode, "dlopen"))  {
        for (int i = 0; i < 60; i++)
            sleep(1);
    }  else  {
        sleep(1);
    }
    return 0;
}
