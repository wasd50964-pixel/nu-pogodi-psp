#include "save.h"

#include <pspiofilemgr.h>

#define SAVE_DIR  "ms0:/PSP/SAVEDATA/NuPogodi"
#define SAVE_FILE SAVE_DIR "/score.dat"
#define SAVE_MAGIC 0x4E504744u /* "NPGD" */

typedef struct {
    unsigned int magic;
    unsigned int best;
} SaveData;

int save_load_best(void)
{
    SaveData d;

    SceUID fd = sceIoOpen(SAVE_FILE, PSP_O_RDONLY, 0);
    if (fd < 0)
        return 0;

    int read = sceIoRead(fd, &d, sizeof(d));
    sceIoClose(fd);

    if (read != (int)sizeof(d))
        return 0;
    if (d.magic != SAVE_MAGIC)
        return 0;
    if (d.best > 1000000u)
        return 0;

    return (int)d.best;
}

void save_store_best(int best)
{
    sceIoMkdir(SAVE_DIR, 0777);

    SceUID fd = sceIoOpen(SAVE_FILE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd < 0)
        return;

    SaveData d;
    d.magic = SAVE_MAGIC;
    d.best = (unsigned int)best;

    sceIoWrite(fd, &d, sizeof(d));
    sceIoClose(fd);
}
