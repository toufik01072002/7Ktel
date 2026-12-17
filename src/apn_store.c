#define _GNU_SOURCE
#include "7ktel/apn_store.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int parent_is_private(const char *path, char *dir, size_t cap)
{
    const char *slash = strrchr(path, '/');
    struct stat st;
    size_t n;
    if (!slash || slash == path || !slash[1]) return -EINVAL;
    n = (size_t)(slash - path);
    if (n >= cap) return -ENAMETOOLONG;
    memcpy(dir, path, n); dir[n] = '\0';
    if (lstat(dir, &st) != 0) return -errno;
    if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid() || (st.st_mode & 077) != 0)
        return -EACCES;
    return 0;
}
static int auth_parse(const char *s, enum ktel_apn_auth *a)
{
    if (!strcmp(s,"none")) *a=KTEL_APN_AUTH_NONE;
    else if (!strcmp(s,"pap")) *a=KTEL_APN_AUTH_PAP;
    else if (!strcmp(s,"chap")) *a=KTEL_APN_AUTH_CHAP;
    else if (!strcmp(s,"pap-chap")) *a=KTEL_APN_AUTH_PAP_CHAP;
    else return -EINVAL;
    return 0;
}
static int read_field(FILE *f, char *out, size_t cap)
{
    size_t n;
    if (!fgets(out,(int)cap,f)) return -EINVAL;
    n=strlen(out);
    if (!n || out[n-1]!='\n') return -EINVAL;
    out[n-1]='\0';
    return 0;
}
int ktel_apn_store_save(const char *path, const struct ktel_apn_profile *p)
{
    char dir[512], temp[1024];
    int fd=-1, dfd=-1, rc, n;
    FILE *f=NULL;
    if (!path || path[0]!='/' || !p) return -EINVAL;
    rc=ktel_apn_profile_validate(p); if (rc) return rc;
    rc=parent_is_private(path,dir,sizeof(dir)); if (rc) return rc;
    n=snprintf(temp,sizeof(temp),"%s.tmp.XXXXXX",path);
    if (n<0 || (size_t)n>=sizeof(temp)) return -ENAMETOOLONG;
    fd=mkstemp(temp); if (fd<0) return -errno;
    if (fchmod(fd,0600)!=0) { rc=-errno; goto done; }
    f=fdopen(fd,"w"); if (!f) { rc=-errno; goto done; }
    fd=-1;
    if (fprintf(f,"7KTEL-APN-1\n%s\n%s\n%s\n%s\n%s\n",p->name,p->apn,
                ktel_apn_auth_name(p->auth),p->username,p->password)<0) {
        rc=-EIO; goto done;
    }
    if (fflush(f)!=0 || fsync(fileno(f))!=0) { rc=-errno; goto done; }
    if (fclose(f)!=0) { f=NULL; rc=-errno; goto done; }
    f=NULL;
    if (rename(temp,path)!=0) { rc=-errno; goto done; }
    dfd=open(dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if (dfd<0) { rc=-errno; goto done; }
    if (fsync(dfd)!=0) { rc=-errno; goto done; }
    rc=0;
done:
    if (f) fclose(f);
    if (fd>=0) close(fd);
    if (rc) unlink(temp);
    if (dfd>=0) close(dfd);
    return rc;
}
int ktel_apn_store_load(const char *path, struct ktel_apn_profile *out)
{
    int fd,rc=0;
    struct stat st;
    FILE *f;
    char head[32], auth[16], extra;
    struct ktel_apn_profile p={0};
    if (!path || path[0]!='/' || !out) return -EINVAL;
    fd=open(path,O_RDONLY|O_CLOEXEC|O_NOFOLLOW);
    if (fd<0) return -errno;
    if (fstat(fd,&st)!=0) { rc=-errno; close(fd); return rc; }
    if (!S_ISREG(st.st_mode) || st.st_uid!=geteuid() ||
        (st.st_mode&077)!=0 || st.st_size>512) { close(fd); return -EACCES; }
    f=fdopen(fd,"r"); if (!f) { rc=-errno; close(fd); return rc; }
    if (read_field(f,head,sizeof(head)) || strcmp(head,"7KTEL-APN-1") ||
        read_field(f,p.name,sizeof(p.name)) ||
        read_field(f,p.apn,sizeof(p.apn)) ||
        read_field(f,auth,sizeof(auth)) ||
        read_field(f,p.username,sizeof(p.username)) ||
        read_field(f,p.password,sizeof(p.password)) || fgetc(f)!=EOF) rc=-EINVAL;
    else rc=auth_parse(auth,&p.auth);
    if (!rc) rc=ktel_apn_profile_validate(&p);
    if (fclose(f)!=0 && !rc) rc=-errno;
    if (!rc) *out=p; else ktel_apn_profile_clear_secrets(&p);
    return rc;
}
int ktel_apn_store_remove(const char *path)
{
    char dir[512];
    int rc;
    if (!path || path[0]!='/') return -EINVAL;
    rc=parent_is_private(path,dir,sizeof(dir)); if (rc) return rc;
    if (unlink(path)!=0) return -errno;
    return 0;
}
