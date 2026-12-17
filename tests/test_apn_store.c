#define _GNU_SOURCE
#include "7ktel/apn_store.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void)
{
    char dir[]="/tmp/7ktel-apn-XXXXXX", path[256], linkpath[256];
    struct ktel_apn_profile in={.name="Operator profile",.apn="internet.example",
        .auth=KTEL_APN_AUTH_PAP,.username="test-user",.password="test-secret"};
    struct ktel_apn_profile out={0};
    struct stat st;
    assert(mkdtemp(dir)!=NULL);
    assert(chmod(dir,0700)==0);
    assert(snprintf(path,sizeof(path),"%s/profile",dir)>0);
    assert(snprintf(linkpath,sizeof(linkpath),"%s/link",dir)>0);
    assert(ktel_apn_store_save(path,&in)==0);
    assert(stat(path,&st)==0 && (st.st_mode&0777)==0600);
    assert(ktel_apn_store_load(path,&out)==0);
    assert(!strcmp(in.name,out.name) && !strcmp(in.apn,out.apn));
    assert(in.auth==out.auth && !strcmp(in.username,out.username));
    assert(!strcmp(in.password,out.password));
    assert(symlink(path,linkpath)==0);
    assert(ktel_apn_store_load(linkpath,&out)<0);
    assert(unlink(linkpath)==0);
    ktel_apn_profile_clear_secrets(&out);
    assert(out.username[0]=='\0' && out.password[0]=='\0');
    assert(ktel_apn_store_remove(path)==0);
    assert(rmdir(dir)==0);
    puts("APN store tests passed");
    return 0;
}
