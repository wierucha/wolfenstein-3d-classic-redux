#ifndef BACKUP_H
#define BACKUP_H

typedef unsigned char byte_t;

int Backup_Pack (const char *folder, const char *program, const char *archive);
int Backup_Restore (const char *folder, const char *archive);

#endif
