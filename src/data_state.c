#include "7ktel/data_state.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
void ktel_data_state_init(struct ktel_data_state *s){if(s)memset(s,0,sizeof(*s));}
int ktel_data_state_set_registration(struct ktel_data_state*s,enum ktel_network_registration v){if(!s||v<0||v>=KTEL_REG_COUNT)return -EINVAL;if(s->registration!=v){s->registration=v;s->sequence++;}return 0;}
int ktel_data_state_set_technology(struct ktel_data_state*s,enum ktel_radio_technology v){if(!s||v<0||v>=KTEL_RAT_COUNT)return -EINVAL;if(s->technology!=v){s->technology=v;s->sequence++;}return 0;}
int ktel_data_state_set_session(struct ktel_data_state*s,enum ktel_data_session v){if(!s||v<0||v>=KTEL_SESSION_COUNT)return -EINVAL;if(s->session!=v){s->session=v;s->sequence++;}return 0;}
static int valid_ifname(const char*n){size_t i,z;if(!n)return 0;z=strlen(n);if(!z||z>KTEL_DATA_IFNAME_MAX)return 0;for(i=0;i<z;i++){unsigned char c=(unsigned char)n[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return 0;}return 1;}
int ktel_data_state_set_interface(struct ktel_data_state*s,const char*n,enum ktel_interface_state v,uint64_t rx,uint64_t tx){if(!s||v<0||v>=KTEL_IF_COUNT)return -EINVAL;if(v!=KTEL_IF_UNKNOWN&&!valid_ifname(n))return -EINVAL;if(n&&n[0]&&!valid_ifname(n))return -EINVAL;if(s->interface_state!=v||strcmp(s->interface_name,n?n:"")||s->rx_bytes!=rx||s->tx_bytes!=tx){s->interface_state=v;if(n)snprintf(s->interface_name,sizeof(s->interface_name),"%s",n);else s->interface_name[0]='\0';s->rx_bytes=rx;s->tx_bytes=tx;s->sequence++;}return 0;}
const char *ktel_registration_name(enum ktel_network_registration v){static const char*const n[]={"unknown","not_registered","searching","registered","denied","roaming"};return v>=0&&v<KTEL_REG_COUNT?n[v]:"unknown";}
const char *ktel_radio_technology_name(enum ktel_radio_technology v){static const char*const n[]={"unknown","gprs","edge","umts","hspa","lte","nr"};return v>=0&&v<KTEL_RAT_COUNT?n[v]:"unknown";}
const char *ktel_data_session_name(enum ktel_data_session v){static const char*const n[]={"unknown","inactive","activating","active","failed"};return v>=0&&v<KTEL_SESSION_COUNT?n[v]:"unknown";}
const char *ktel_interface_state_name(enum ktel_interface_state v){static const char*const n[]={"unknown","down","up"};return v>=0&&v<KTEL_IF_COUNT?n[v]:"unknown";}
