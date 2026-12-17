#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "7ktel/sim.h"
#include "7ktel/event.h"

static void secure_clear(char *value,size_t length){volatile char *p=value;while(length--)*p++='\0';}
static int digits_only(const char *v,size_t min,size_t max){size_t i,n;if(!v)return 0;n=strlen(v);if(n<min||n>max)return 0;for(i=0;i<n;i++)if(v[i]<'0'||v[i]>'9')return 0;return 1;}
static int publish_event(struct ktel_event_bus *bus,enum ktel_event_type type,uint64_t sequence,enum ktel_sim_status status,enum ktel_sim_authentication authentication){struct ktel_event e;if(!bus)return -EINVAL;memset(&e,0,sizeof(e));e.type=type;e.sequence=sequence;e.sim_status=status;e.authentication=authentication;return ktel_event_publish(bus,&e);}

void ktel_sim_state_init(struct ktel_sim_state *s){if(s){s->status=KTEL_SIM_UNKNOWN;s->sequence=0;}}
int ktel_sim_state_set(struct ktel_sim_state *s,enum ktel_sim_status v){if(!s||v<KTEL_SIM_UNKNOWN||v>=KTEL_SIM_STATUS_COUNT)return -EINVAL;if(s->status!=v){s->status=v;++s->sequence;}return 0;}
int ktel_sim_state_set_evented(struct ktel_sim_state *s,enum ktel_sim_status v,struct ktel_event_bus *bus){uint64_t before;int rc;if(!s||!bus)return -EINVAL;before=s->sequence;rc=ktel_sim_state_set(s,v);if(rc)return rc;if(s->sequence!=before)return publish_event(bus,KTEL_EVENT_SIM_STATUS,s->sequence,s->status,KTEL_SIM_AUTH_UNKNOWN);return 0;}
const char *ktel_sim_status_name(enum ktel_sim_status v){switch(v){case KTEL_SIM_UNKNOWN:return "unknown";case KTEL_SIM_ABSENT:return "absent";case KTEL_SIM_NOT_READY:return "not_ready";case KTEL_SIM_PIN_REQUIRED:return "pin_required";case KTEL_SIM_PUK_REQUIRED:return "puk_required";case KTEL_SIM_READY:return "ready";case KTEL_SIM_ERROR:return "error";default:return "invalid";}}
void ktel_sim_identity_init(struct ktel_sim_identity *i){if(i){memset(i,0,sizeof(*i));i->authentication=KTEL_SIM_AUTH_UNKNOWN;}}
void ktel_sim_identity_clear(struct ktel_sim_identity *i){if(!i)return;secure_clear(i->iccid,sizeof(i->iccid));secure_clear(i->imsi,sizeof(i->imsi));if(i->authentication!=KTEL_SIM_AUTH_UNKNOWN||i->iccid[0]!='\0'||i->imsi[0]!='\0')++i->sequence;i->authentication=KTEL_SIM_AUTH_UNKNOWN;}
int ktel_sim_identity_clear_evented(struct ktel_sim_identity *i,struct ktel_event_bus *bus){uint64_t before;if(!i||!bus)return -EINVAL;before=i->sequence;ktel_sim_identity_clear(i);if(i->sequence!=before)return publish_event(bus,KTEL_EVENT_SIM_IDENTITY_CHANGED,i->sequence,KTEL_SIM_UNKNOWN,i->authentication);return 0;}
int ktel_sim_identity_set_iccid(struct ktel_sim_identity *i,const char *v){size_t n;if(!i||!digits_only(v,19u,KTEL_SIM_ICCID_MAX))return -EINVAL;n=strlen(v);if(strcmp(i->iccid,v)){secure_clear(i->iccid,sizeof(i->iccid));memcpy(i->iccid,v,n);++i->sequence;}return 0;}
int ktel_sim_identity_set_iccid_evented(struct ktel_sim_identity *i,const char *v,struct ktel_event_bus *bus){uint64_t before;int rc;if(!i||!bus)return -EINVAL;before=i->sequence;rc=ktel_sim_identity_set_iccid(i,v);if(rc)return rc;if(i->sequence!=before)return publish_event(bus,KTEL_EVENT_SIM_IDENTITY_CHANGED,i->sequence,KTEL_SIM_UNKNOWN,i->authentication);return 0;}
int ktel_sim_identity_set_imsi(struct ktel_sim_identity *i,const char *v){size_t n;if(!i||!digits_only(v,14u,KTEL_SIM_IMSI_MAX))return -EINVAL;n=strlen(v);if(strcmp(i->imsi,v)){secure_clear(i->imsi,sizeof(i->imsi));memcpy(i->imsi,v,n);++i->sequence;}return 0;}
int ktel_sim_identity_set_imsi_evented(struct ktel_sim_identity *i,const char *v,struct ktel_event_bus *bus){uint64_t before;int rc;if(!i||!bus)return -EINVAL;before=i->sequence;rc=ktel_sim_identity_set_imsi(i,v);if(rc)return rc;if(i->sequence!=before)return publish_event(bus,KTEL_EVENT_SIM_IDENTITY_CHANGED,i->sequence,KTEL_SIM_UNKNOWN,i->authentication);return 0;}
int ktel_sim_identity_set_authentication(struct ktel_sim_identity *i,enum ktel_sim_authentication v){if(!i||v<KTEL_SIM_AUTH_UNKNOWN||v>=KTEL_SIM_AUTH_COUNT)return -EINVAL;if(i->authentication!=v){i->authentication=v;++i->sequence;}return 0;}
int ktel_sim_identity_set_authentication_evented(struct ktel_sim_identity *i,enum ktel_sim_authentication v,struct ktel_event_bus *bus){uint64_t before;int rc;if(!i||!bus)return -EINVAL;before=i->sequence;rc=ktel_sim_identity_set_authentication(i,v);if(rc)return rc;if(i->sequence!=before)return publish_event(bus,KTEL_EVENT_SIM_AUTHENTICATION,i->sequence,KTEL_SIM_UNKNOWN,i->authentication);return 0;}
int ktel_sim_identity_has_iccid(const struct ktel_sim_identity *i){return i&&i->iccid[0]!='\0';}
int ktel_sim_identity_has_imsi(const struct ktel_sim_identity *i){return i&&i->imsi[0]!='\0';}
const char *ktel_sim_authentication_name(enum ktel_sim_authentication v){switch(v){case KTEL_SIM_AUTH_UNKNOWN:return "unknown";case KTEL_SIM_AUTH_NOT_AUTHENTICATED:return "not_authenticated";case KTEL_SIM_AUTH_AUTHENTICATED:return "authenticated";case KTEL_SIM_AUTH_REJECTED:return "rejected";default:return "invalid";}}
