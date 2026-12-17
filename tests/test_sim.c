#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "7ktel/sim.h"
int main(void){
 struct ktel_sim_state s;struct ktel_sim_identity i;
 ktel_sim_state_init(&s);assert(s.status==KTEL_SIM_UNKNOWN&&s.sequence==0);
 assert(ktel_sim_state_set(&s,KTEL_SIM_ABSENT)==0&&s.sequence==1);
 assert(ktel_sim_state_set(&s,KTEL_SIM_ABSENT)==0&&s.sequence==1);
 assert(ktel_sim_state_set(&s,KTEL_SIM_PIN_REQUIRED)==0);
 assert(ktel_sim_state_set(&s,KTEL_SIM_PUK_REQUIRED)==0);
 assert(ktel_sim_state_set(&s,KTEL_SIM_READY)==0);
 assert(ktel_sim_state_set(&s,KTEL_SIM_ERROR)==0&&s.sequence==5);
 assert(ktel_sim_state_set(&s,(enum ktel_sim_status)99)==-EINVAL);
 assert(ktel_sim_state_set(NULL,KTEL_SIM_READY)==-EINVAL);
 assert(strcmp(ktel_sim_status_name((enum ktel_sim_status)99),"invalid")==0);
 ktel_sim_identity_init(&i);assert(!ktel_sim_identity_has_iccid(&i));assert(!ktel_sim_identity_has_imsi(&i));
 assert(ktel_sim_identity_set_iccid(&i,"8933101234567890123")==0);
 assert(ktel_sim_identity_set_iccid(&i,"8933101234567890123")==0&&i.sequence==1);
 assert(ktel_sim_identity_set_iccid(&i,"1234")==-EINVAL);
 assert(ktel_sim_identity_set_iccid(&i,"893310123456789012X")==-EINVAL);
 assert(ktel_sim_identity_set_imsi(&i,"603010123456789")==0&&i.sequence==2);
 assert(ktel_sim_identity_set_imsi(&i,"60301")==-EINVAL);
 assert(ktel_sim_identity_set_authentication(&i,KTEL_SIM_AUTH_AUTHENTICATED)==0&&i.sequence==3);
 assert(strcmp(ktel_sim_authentication_name(i.authentication),"authenticated")==0);
 assert(ktel_sim_identity_set_authentication(&i,(enum ktel_sim_authentication)99)==-EINVAL);
 ktel_sim_identity_clear(&i);assert(!ktel_sim_identity_has_iccid(&i));assert(!ktel_sim_identity_has_imsi(&i));
 assert(i.authentication==KTEL_SIM_AUTH_UNKNOWN&&i.sequence==4);
 puts("SIM state and identity tests: PASS");return 0;
}
