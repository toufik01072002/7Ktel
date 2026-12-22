#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "7ktel/client.h"
#include "7ktel/data_state.h"
#include "7ktel/sim_ui.h"

enum page { HOME, PHONE, SMS, DATA, SIM, SETTINGS, APN_EDIT };
static const enum page nav_pages[4] = { HOME, DATA, SIM, SETTINGS };
static const char *fonts[] = {
    "/usr/share/fonts/ttf-dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", NULL
};
static void rect(SDL_Renderer *r, int x, int y, int w, int h,
                 int red, int green, int blue) {
    SDL_Rect q = {x,y,w,h};
    SDL_SetRenderDrawColor(r, red, green, blue, 255);
    SDL_RenderFillRect(r, &q);
}
static void label(SDL_Renderer *r, TTF_Font *f, const char *s,
                  int x, int y, int maxw, SDL_Color c) {
    SDL_Surface *p = TTF_RenderUTF8_Blended(f, s, c);
    SDL_Texture *t;
    SDL_Rect d;
    if (!p) return;
    t = SDL_CreateTextureFromSurface(r, p);
    if (!t) { SDL_FreeSurface(p); return; }
    d.x=x; d.y=y; d.w=p->w; d.h=p->h;
    if (maxw > 0 && d.w > maxw) { d.h=d.h*maxw/d.w; d.w=maxw; }
    SDL_RenderCopy(r,t,NULL,&d);
    SDL_DestroyTexture(t); SDL_FreeSurface(p);
}
static TTF_Font *load_font(void) {
    int i;
    for (i=0; fonts[i]; ++i) {
        TTF_Font *f=TTF_OpenFont(fonts[i],22);
        if (f) return f;
    }
    return NULL;
}
static void sysread(const char *path,char *out,size_t cap,const char *fallback) {
    FILE *f=fopen(path,"r"); size_t n;
    if (!f) { snprintf(out,cap,"%s",fallback); return; }
    n=fread(out,1,cap-1,f); fclose(f);
    while (n && (out[n-1]=='\n'||out[n-1]=='\r'||out[n-1]==' ')) --n;
    out[n]='\0'; if (!n) snprintf(out,cap,"%s",fallback);
}
static void network(char *name,char *state,char *carrier,char *rx,char *tx) {
    unsigned i;
    snprintf(name,16,"Aucune"); snprintf(state,32,"Indisponible");
    snprintf(carrier,16,"Inconnu"); snprintf(rx,32,"--"); snprintf(tx,32,"--");
    for(i=0;i<8;i++) {
        char p[128]; snprintf(name,16,"rmnet%u",i);
        snprintf(p,sizeof(p),"/sys/class/net/%s",name);
        if (access(p,F_OK)!=0) continue;
        snprintf(p,sizeof(p),"/sys/class/net/%s/operstate",name);
        sysread(p,state,32,"Inconnu");
        snprintf(p,sizeof(p),"/sys/class/net/%s/carrier",name);
        sysread(p,carrier,16,"Inconnu");
        if(strcmp(state,"unknown")==0 || strcmp(state,"Inconnu")==0) {
            char flags_text[32], *end=NULL;
            unsigned long flags=0;
            snprintf(p,sizeof(p),"/sys/class/net/%s/flags",name);
            sysread(p,flags_text,sizeof(flags_text),"");
            if(flags_text[0]) {
                flags=strtoul(flags_text,&end,0);
                if(end && end!=flags_text && *end=='\0') {
                    if(!(flags&0x1UL)) snprintf(state,32,"DOWN");
                    else if((flags&0x10000UL) || strcmp(carrier,"1")==0)
                        snprintf(state,32,"UP / lien actif");
                    else snprintf(state,32,"UP / sans porteuse");
                }
            }
        }
        snprintf(p,sizeof(p),"/sys/class/net/%s/statistics/rx_bytes",name);
        sysread(p,rx,32,"--");
        snprintf(p,sizeof(p),"/sys/class/net/%s/statistics/tx_bytes",name);
        sysread(p,tx,32,"--"); return;
    }
}
static void json_field(const char *json,const char *key,char *out,size_t cap,const char *fallback) {
    char marker[64]; const char *p; size_t n=0;
    if (!json || !key || !out || cap<2) return;
    snprintf(marker,sizeof(marker),"\"%s\":\"",key);
    p=strstr(json,marker);
    if (!p) { snprintf(out,cap,"%s",fallback); return; }
    p+=strlen(marker);
    while (p[n] && p[n]!='"' && n+1<cap) { out[n]=p[n]; ++n; }
    if (p[n]!='"') { snprintf(out,cap,"%s",fallback); return; }
    out[n]='\0';
}
static void json_value_field(const char *json,const char *key,char *out,size_t cap,const char *fallback) {
    char marker[64]; const char *p; size_t n=0;
    if (!json || !key || !out || cap<2) return;
    snprintf(marker,sizeof(marker),"\"%s\":",key);
    p=strstr(json,marker);
    if (!p) { snprintf(out,cap,"%s",fallback); return; }
    p+=strlen(marker);
    while (*p==' ' || *p=='\t') ++p;
    if (*p=='"') ++p;
    while (p[n] && p[n]!='"' && p[n]!=',' && p[n]!='}' && n+1<cap) {
        out[n]=p[n];
        ++n;
    }
    out[n]='\0';
    if (!n) snprintf(out,cap,"%s",fallback);
}

static void sim_status(char *status,size_t status_cap,char *source,size_t source_cap,char *hardware,size_t hardware_cap,
                       char *binder,size_t binder_cap,char *ipc,size_t ipc_cap,char *detect,size_t detect_cap) {
    char response[KTEL_CLIENT_RESPONSE_MAX];
    char *end = NULL;
    const char *field;
    unsigned long value;
    if (ktel_client_request(NULL,"sim-status",response,sizeof(response)) != 0) {
        snprintf(status,status_cap,"unknown");
        snprintf(source,source_cap,"unavailable");
        snprintf(hardware,hardware_cap,"false");
        snprintf(binder,binder_cap,"indisponible");
        snprintf(ipc,ipc_cap,"indisponible");
        snprintf(detect,detect_cap,"unknown");
        return;
    }
    json_field(response,"sim",status,status_cap,"unknown");
    json_field(response,"source",source,source_cap,"offline");
    if (strcmp(source,"backend") == 0)
        snprintf(source,source_cap,"oFono / Binder");
    json_field(response,"physical_detect",detect,detect_cap,"unknown");
    snprintf(hardware,hardware_cap,"%s",
             strstr(response,"\"hardware_access\":true") ? "true" : "false");
    field = strstr(response,"\"binder_nodes\":");
    value = field ? strtoul(field + 15,&end,10) : 0;
    snprintf(binder,binder_cap,"%lu/3",value <= 3 ? value : 0);
    field = strstr(response,"\"modem_ipc_nodes\":");
    value = field ? strtoul(field + 18,&end,10) : 0;
    snprintf(ipc,ipc_cap,"%lu/2",value <= 2 ? value : 0);
}
static void apn_status(char *state,size_t state_cap,char *apn,size_t apn_cap,char *auth,size_t auth_cap) {
    char response[KTEL_CLIENT_RESPONSE_MAX];
    if (ktel_client_request(NULL,"apn-status",response,sizeof(response))!=0) {
        snprintf(state,state_cap,"Service indisponible");
        snprintf(apn,apn_cap,"--"); snprintf(auth,auth_cap,"--"); return;
    }
    if (strstr(response,"\"profile_state\":\"ready\"")) {
        snprintf(state,state_cap,"Profil configure");
        json_field(response,"apn",apn,apn_cap,"--");
        json_field(response,"auth",auth,auth_cap,"--");
    } else if (strstr(response,"\"profile_state\":\"absent\"")) {
        snprintf(state,state_cap,"Aucun profil");
        snprintf(apn,apn_cap,"Non configure"); snprintf(auth,auth_cap,"--");
    } else {
        snprintf(state,state_cap,"Profil indisponible");
        snprintf(apn,apn_cap,"--"); snprintf(auth,auth_cap,"--");
    }
}
static void data_status(char *registration,size_t reg_cap,char *technology,size_t rat_cap,char *session,size_t session_cap,char *ipv4,size_t ipv4_cap,char *ipv6,size_t ipv6_cap) {
 char response[KTEL_CLIENT_RESPONSE_MAX];
 if(ktel_client_request(NULL,"data-status",response,sizeof(response))!=0){snprintf(registration,reg_cap,"Indisponible");snprintf(technology,rat_cap,"Indisponible");snprintf(session,session_cap,"Indisponible");snprintf(ipv4,ipv4_cap,"--");snprintf(ipv6,ipv6_cap,"--");return;}
 json_field(response,"registration",registration,reg_cap,"unknown");
 json_field(response,"technology",technology,rat_cap,"unknown");
 json_field(response,"session",session,session_cap,"unknown");
 json_field(response,"ipv4",ipv4,ipv4_cap,"--");
 json_field(response,"ipv6",ipv6,ipv6_cap,"--");
}

static void radio_status(char *registration,size_t reg_cap,char *technology,size_t rat_cap,char *plmn,size_t plmn_cap,char *source,size_t source_cap,char *operator_name,size_t operator_cap,char *signal,size_t signal_cap) {
    char response[KTEL_CLIENT_RESPONSE_MAX];
    if (ktel_client_request(NULL,"radio-status",response,sizeof(response)) != 0) {
        snprintf(registration,reg_cap,"Indisponible");
        snprintf(technology,rat_cap,"Inconnue");
        snprintf(plmn,plmn_cap,"--");
        snprintf(source,source_cap,"Service indisponible");
        snprintf(operator_name,operator_cap,"--");
        snprintf(signal,signal_cap,"--");
        return;
    }
    json_field(response,"registration",registration,reg_cap,"unknown");
    json_field(response,"technology",technology,rat_cap,"unknown");
    json_field(response,"plmn",plmn,plmn_cap,"--");
    json_field(response,"radio_source",source,source_cap,"unavailable");
    if (strcmp(source,"ofono-dbus") == 0)
        snprintf(source,source_cap,"oFono Binder");
    json_field(response,"operator_name",operator_name,operator_cap,"--");
    json_value_field(response,"signal_percent",signal,signal_cap,"--");
    if (strcmp(plmn,"null") == 0) snprintf(plmn,plmn_cap,"--");
    if (strcmp(operator_name,"null") == 0) snprintf(operator_name,operator_cap,"--");
    if (strcmp(signal,"null") == 0) snprintf(signal,signal_cap,"--");
}

static int data_control_status(char *state,size_t state_cap) {
    char response[KTEL_CLIENT_RESPONSE_MAX], available[8];
    if (ktel_client_request(NULL,"data-control-status",response,sizeof(response)) != 0) {
        snprintf(state,state_cap,"unavailable");
        return 0;
    }
    json_field(response,"state",state,state_cap,"unavailable");
    json_field(response,"backend_available",available,sizeof(available),"false");
    return strcmp(available,"true") == 0;
}

static int data_control_set(int enabled) {
    char response[KTEL_CLIENT_RESPONSE_MAX];
    const char *command = enabled ? "data-enable" : "data-disable";
    const char *expected = enabled ? "\"state\":\"enabled\"" :
                                     "\"state\":\"disabled\"";
    if (ktel_client_request(NULL,command,response,sizeof(response)) != 0)
        return -1;
    return strstr(response,"\"accepted\":true") &&
           strstr(response,expected) ? 0 : -1;
}
static void utf8_backspace(char *value)
{
    size_t n;
    if (!value) return;
    n = strlen(value);
    if (!n) return;
    do { --n; } while (n > 0 && (((unsigned char)value[n] & 0xc0u) == 0x80u));
    value[n] = '\0';
}
static uint64_t counter_value(const char *value) {
    char *end = NULL;
    unsigned long long parsed;
    if (!value || !value[0] || value[0] == '-') return 0;
    parsed = strtoull(value, &end, 10);
    return end && end != value && *end == '\0' ? (uint64_t)parsed : 0;
}
static void format_size(uint64_t bytes, char *out, size_t cap) {
    double value = (double)bytes;
    const char *unit = "o";
    if (value >= 1024.0) { value /= 1024.0; unit = "Ko"; }
    if (value >= 1024.0) { value /= 1024.0; unit = "Mo"; }
    if (value >= 1024.0) { value /= 1024.0; unit = "Go"; }
    snprintf(out, cap, "%.1f %s", value, unit);
}
static void format_rate(double bytes_per_second, char *out, size_t cap) {
    const char *unit = "o/s";
    if (bytes_per_second >= 1024.0) { bytes_per_second /= 1024.0; unit = "Ko/s"; }
    if (bytes_per_second >= 1024.0) { bytes_per_second /= 1024.0; unit = "Mo/s"; }
    snprintf(out, cap, "%.1f %s", bytes_per_second, unit);
}
static void card(SDL_Renderer *r,TTF_Font *f,int x,int y,int w,int h,
                 const char *head,const char *value,const char *detail) {
    SDL_Color a={245,248,255,255}, b={160,176,198,255};
    rect(r,x,y,w,h,28,41,60);
    label(r,f,head,x+18,y+14,w-36,b);
    label(r,f,value,x+18,y+52,w-36,a);
    label(r,f,detail,x+18,y+h-36,w-36,b);
}
int main(int argc,char **argv) {
    SDL_Window *win; SDL_Renderer *ren; TTF_Font *font; SDL_Event ev;
    enum page current=HOME; int running=1,w=720,h=1560; Uint32 refresh=0,net_sample=0;
    uint64_t previous_rx=0,previous_tx=0;
    char rx_total[32]="--",tx_total[32]="--",rx_rate[32]="0 o/s",tx_rate[32]="0 o/s";
    char traffic_value[96]="RX -- / TX --",traffic_detail[96]="RX 0 o/s / TX 0 o/s";
    char dial_number[40]="";
    char sms_number[40]="", sms_body[321]="";
    int sms_field=0;
    char edit_name[KTEL_APN_NAME_MAX+1u]="", edit_apn[KTEL_APN_VALUE_MAX+1u]="";
    char edit_user[KTEL_APN_USER_MAX+1u]="", edit_password[KTEL_APN_PASSWORD_MAX+1u]="";
    char edit_message[96]=""; enum ktel_apn_auth edit_auth=KTEL_APN_AUTH_NONE; int edit_field=0;
    int daemon_ok=0; char daemon_text[96]="Service modem indisponible";
    char ifname[16],state[32],carrier[16],rx[32],tx[32];
    char apn_state[40]="Etat APN inconnu",apn[104]="--",apn_auth[20]="--";
    char registration[32]="Inconnu",technology[20]="Inconnue",session_state[24]="Inconnue";
    char radio_registration[32]="Inconnu",radio_technology[20]="Inconnue";
    char radio_plmn[16]="--",radio_source[24]="unavailable";
    char radio_operator[64]="--",radio_signal[16]="--";
    char radio_detail[256]="RAT inconnue - PLMN indisponible";
    char radio_signal_detail[64]="Signal : non disponible";
    char radio_source_detail[80]="Source radio : indisponible";
    char sim_state[32]="unknown",sim_source[32]="offline",sim_hardware[8]="false";
    char sim_detect[16]="unknown";
    char runtime_binder[24]="--/3",runtime_ipc[24]="--/2";
    char sim_test_message[112]="Signal SIM brut en attente de lecture";
    char ipv4[KTEL_DATA_IPV4_MAX+1u]="--",ipv6[KTEL_DATA_IPV6_MAX+1u]="--";
    char data_control[24]="unavailable",data_control_message[96]="";
    int data_backend_available=0;
    SDL_Color white={245,248,255,255},muted={160,176,198,255};
    if(argc==2 && strcmp(argv[1],"--version")==0) { puts("7ktel-ui 0.5.0"); return 0; }
    if(argc!=1) { fprintf(stderr,"Usage: %s [--version]\n",argv[0]); return 2; }
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0) { fprintf(stderr,"%s\n",SDL_GetError()); return 1; }
    if(TTF_Init()!=0) { fprintf(stderr,"%s\n",TTF_GetError()); SDL_Quit(); return 1; }
    win=SDL_CreateWindow("7Ktel",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                         720,1560,SDL_WINDOW_FULLSCREEN_DESKTOP|SDL_WINDOW_RESIZABLE);
    if(!win) { fprintf(stderr,"%s\n",SDL_GetError()); TTF_Quit(); SDL_Quit(); return 1; }
    ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if(!ren) { fprintf(stderr,"%s\n",SDL_GetError()); SDL_DestroyWindow(win); TTF_Quit(); SDL_Quit(); return 1; }
    font=load_font();
    if(!font) { fprintf(stderr,"DejaVu Sans font not found\n"); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); TTF_Quit(); SDL_Quit(); return 1; }
    SDL_GetRendererOutputSize(ren,&w,&h);
    /* Populate every visible value before the first frame. */
    network(ifname,state,carrier,rx,tx);
    {
        char response[KTEL_CLIENT_RESPONSE_MAX];
        daemon_ok = ktel_client_request(NULL,"status",response,sizeof(response)) == 0;
        snprintf(daemon_text,sizeof(daemon_text),"%s",daemon_ok?"API locale active":"Service modem indisponible");
    }
    apn_status(apn_state,sizeof(apn_state),apn,sizeof(apn),apn_auth,sizeof(apn_auth));
    data_status(registration,sizeof(registration),technology,sizeof(technology),session_state,sizeof(session_state),ipv4,sizeof(ipv4),ipv6,sizeof(ipv6));
    radio_status(radio_registration,sizeof(radio_registration),radio_technology,sizeof(radio_technology),radio_plmn,sizeof(radio_plmn),radio_source,sizeof(radio_source),radio_operator,sizeof(radio_operator),radio_signal,sizeof(radio_signal));
    snprintf(radio_detail,sizeof(radio_detail),"Operateur : %s - RAT : %s - Signal : %s - PLMN : %s",radio_operator,radio_technology,radio_signal,radio_plmn);
    if (strcmp(radio_signal,"--") != 0)
        snprintf(radio_signal_detail,sizeof(radio_signal_detail),"Signal : %s%%",radio_signal);
    snprintf(radio_source_detail,sizeof(radio_source_detail),"Source radio : %s",radio_source);
    data_backend_available=data_control_status(data_control,sizeof(data_control));
    sim_status(sim_state,sizeof(sim_state),sim_source,sizeof(sim_source),
               sim_hardware,sizeof(sim_hardware),runtime_binder,sizeof(runtime_binder),
               runtime_ipc,sizeof(runtime_ipc),sim_detect,sizeof(sim_detect));
    previous_rx=counter_value(rx); previous_tx=counter_value(tx);
    format_size(previous_rx,rx_total,sizeof(rx_total));
    format_size(previous_tx,tx_total,sizeof(tx_total));
    net_sample=SDL_GetTicks();
    refresh=net_sample;
    while(running) {
        while(SDL_PollEvent(&ev)) {
            int x=-1,y=-1;
            if(ev.type==SDL_QUIT) running=0;
            else if(ev.type==SDL_WINDOWEVENT && ev.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)
                SDL_GetRendererOutputSize(ren,&w,&h);
            else if(ev.type==SDL_MOUSEBUTTONDOWN) { x=ev.button.x; y=ev.button.y; }
            else if(ev.type==SDL_FINGERDOWN) { x=(int)(ev.tfinger.x*w); y=(int)(ev.tfinger.y*h); }
            else if(ev.type==SDL_TEXTINPUT && current==PHONE) {
                size_t n=strlen(dial_number), add=strlen(ev.text.text);
                if(n+add<sizeof(dial_number)) memcpy(dial_number+n,ev.text.text,add+1u);
            }
            else if(ev.type==SDL_TEXTINPUT && current==SMS && (sms_field==0 || sms_field==1)) {
                char *v=sms_field==0?sms_number:sms_body;
                size_t cap=sms_field==0?sizeof(sms_number):sizeof(sms_body);
                size_t n=strlen(v), add=strlen(ev.text.text);
                if(n+add<cap) memcpy(v+n,ev.text.text,add+1u);
            }
            else if(ev.type==SDL_TEXTINPUT && current==APN_EDIT && edit_field>=0 && edit_field<4) {
                char *v[4]={edit_name,edit_apn,edit_user,edit_password};
                size_t cap[4]={sizeof(edit_name),sizeof(edit_apn),sizeof(edit_user),sizeof(edit_password)};
                size_t n=strlen(v[edit_field]), add=strlen(ev.text.text);
                if(n+add<cap[edit_field]) memcpy(v[edit_field]+n,ev.text.text,add+1u);
            }
            else if(ev.type==SDL_KEYDOWN && current==PHONE && ev.key.keysym.sym==SDLK_BACKSPACE) {
                utf8_backspace(dial_number);
            }
            else if(ev.type==SDL_KEYDOWN && current==SMS && ev.key.keysym.sym==SDLK_BACKSPACE) {
                char *v=sms_field==0?sms_number:sms_body;
                utf8_backspace(v);
            }
            else if(ev.type==SDL_KEYDOWN && current==APN_EDIT && ev.key.keysym.sym==SDLK_BACKSPACE && edit_field<4) {
                char *v[4]={edit_name,edit_apn,edit_user,edit_password};
                size_t n=strlen(v[edit_field]); if(n) v[edit_field][n-1u]='\0';
            }
            else if(ev.type==SDL_KEYDOWN && ev.key.keysym.sym==SDLK_ESCAPE) {
                if(current==APN_EDIT) { current=DATA; SDL_StopTextInput(); }
                else if(current==SMS) { current=HOME; SDL_StopTextInput(); }
                else running=0;
            }
            else if(ev.type==SDL_KEYDOWN && ev.key.keysym.sym==SDLK_RIGHT && current!=APN_EDIT) { int i; for(i=0;i<4;i++) if(nav_pages[i]==current) break; current=nav_pages[(i+1)%4]; }
            else if(ev.type==SDLK_LEFT && ev.key.keysym.sym==SDLK_LEFT && current!=APN_EDIT) { int i; for(i=0;i<4;i++) if(nav_pages[i]==current) break; current=nav_pages[(i+3)%4]; }
            if(current==DATA && y>=1080 && y<1160) {
                if (!data_backend_available ||
                    (strcmp(data_control,"enabled") != 0 &&
                     strcmp(data_control,"disabled") != 0)) {
                    snprintf(data_control_message,sizeof(data_control_message),
                             "Controle materiel indisponible");
                } else if (data_control_set(strcmp(data_control,"enabled") != 0) == 0) {
                    data_control_message[0]='\0';
                    refresh=0;
                } else {
                    snprintf(data_control_message,sizeof(data_control_message),
                             "Echec de commande - etat non confirme");
                    refresh=0;
                }
            } else if(current==SMS && y>=190 && y<330) { sms_field=0; SDL_StartTextInput();
            } else if(current==SMS && y>=350 && y<850) { sms_field=1; SDL_StartTextInput();
            } else if(current==SMS && y>=900 && y<990) {
                snprintf(data_control_message,sizeof(data_control_message),"Envoi SMS indisponible : backend SMS absent");
            } else if(current==PHONE && y>=180 && y<292) {
                SDL_StartTextInput();
            } else if(current==PHONE && y>=470 && y<1010 && x>=22 && x<w-22) {
                static const char *keys[12]={"1","2","3","4","5","6","7","8","9","*","0","#"};
                int col=(x-22)*3/(w-44); int row=(y-470)/135; int k=row*3+col;
                if(col>=0 && col<3 && row>=0 && row<4 && k<12) {
                    size_t n=strlen(dial_number);
                    if(n+1<sizeof(dial_number)) { dial_number[n]=keys[k][0]; dial_number[n+1]='\\0'; }
                }
            } else if(current==PHONE && y>=1020 && y<1100) {
                size_t n=strlen(dial_number); if(n) dial_number[n-1]='\\0';
            } else if(current==SIM && y>=790 && y<880) {
                refresh=0;
                sim_status(sim_state,sizeof(sim_state),sim_source,sizeof(sim_source),
                           sim_hardware,sizeof(sim_hardware),runtime_binder,sizeof(runtime_binder),
                           runtime_ipc,sizeof(runtime_ipc),sim_detect,sizeof(sim_detect));
                if(strcmp(sim_source,"sysfs")==0)
                    snprintf(sim_test_message,sizeof(sim_test_message),"Etat physique actualise : %s",ktel_sim_ui_label(sim_state));
                else if(strcmp(sim_hardware,"true")==0)
                    snprintf(sim_test_message,sizeof(sim_test_message),"Lecture recue : %s",ktel_sim_ui_label(sim_state));
                else
                    snprintf(sim_test_message,sizeof(sim_test_message),"Detection SIM indisponible : %s",sim_detect);
            } else if(current==DATA && y>=1200 && y<1280) {
                current=APN_EDIT; edit_field=0; edit_message[0]='\0'; SDL_StartTextInput();
            } else if(current==APN_EDIT && y>=190 && y<710) {
                edit_field=(y-190)/130; if(edit_field>3) edit_field=3;
            } else if(current==APN_EDIT && y>=840 && y<920) {
                edit_auth=(enum ktel_apn_auth)((edit_auth+1)%4);
            } else if(current==APN_EDIT && y>=1050 && y<1140) {
                struct ktel_apn_profile p={0}; char response[KTEL_CLIENT_RESPONSE_MAX];
                snprintf(p.name,sizeof(p.name),"%s",edit_name);
                snprintf(p.apn,sizeof(p.apn),"%s",edit_apn);
                snprintf(p.username,sizeof(p.username),"%s",edit_user);
                snprintf(p.password,sizeof(p.password),"%s",edit_password);
                p.auth=edit_auth;
                if(ktel_apn_profile_validate(&p)!=0)
                    snprintf(edit_message,sizeof(edit_message),"Champs invalides");
                else if(ktel_client_apn_save(NULL,&p,response,sizeof(response))!=0 ||
                        !strstr(response,"\"saved\":true"))
                    snprintf(edit_message,sizeof(edit_message),"Echec de sauvegarde");
                else {
                    snprintf(edit_message,sizeof(edit_message),"Profil APN enregistre");
                    memset(edit_password,0,sizeof(edit_password));
                    current=DATA; SDL_StopTextInput(); refresh=0;
                }
                ktel_apn_profile_clear_secrets(&p);
            } else if(current==APN_EDIT && y>=1170 && y<1250) {
                memset(edit_password,0,sizeof(edit_password)); current=DATA; SDL_StopTextInput();
            } else if(y>=h-92 && x>=0 && current!=APN_EDIT) current=nav_pages[(x*4)/w];
        }
        if(SDL_GetTicks()-net_sample>=1000) {
            char next_ifname[16],next_state[32],next_carrier[16],next_rx[32],next_tx[32];
            Uint32 now=SDL_GetTicks();
            uint64_t current_rx,current_tx;
            network(next_ifname,next_state,next_carrier,next_rx,next_tx);
            current_rx=counter_value(next_rx); current_tx=counter_value(next_tx);
            if(strcmp(next_ifname,ifname)!=0 || strcmp(next_ifname,"Aucune")==0) {
                previous_rx=current_rx; previous_tx=current_tx;
                snprintf(rx_rate,sizeof(rx_rate),"0 o/s");
                snprintf(tx_rate,sizeof(tx_rate),"0 o/s");
            } else if(now>net_sample) {
                double seconds=(double)(now-net_sample)/1000.0;
                format_rate(current_rx>=previous_rx?(double)(current_rx-previous_rx)/seconds:0.0,rx_rate,sizeof(rx_rate));
                format_rate(current_tx>=previous_tx?(double)(current_tx-previous_tx)/seconds:0.0,tx_rate,sizeof(tx_rate));
                previous_rx=current_rx; previous_tx=current_tx;
            }
            snprintf(ifname,sizeof(ifname),"%s",next_ifname);
            snprintf(state,sizeof(state),"%s",next_state);
            snprintf(carrier,sizeof(carrier),"%s",next_carrier);
            snprintf(rx,sizeof(rx),"%s",next_rx);
            snprintf(tx,sizeof(tx),"%s",next_tx);
            format_size(current_rx,rx_total,sizeof(rx_total));
            format_size(current_tx,tx_total,sizeof(tx_total));
            snprintf(traffic_value,sizeof(traffic_value),"RX %s / TX %s",rx_total,tx_total);
            snprintf(traffic_detail,sizeof(traffic_detail),"Debit RX %s  |  TX %s",rx_rate,tx_rate);
            net_sample=now;
        }
        if(SDL_GetTicks()-refresh>5000) {
            char response[KTEL_CLIENT_RESPONSE_MAX];
            int rc=ktel_client_request(NULL,"status",response,sizeof(response));
            daemon_ok=(rc==0);
            if(rc!=0) snprintf(daemon_text,sizeof(daemon_text),"Service modem indisponible");
            else if(strstr(response,"\"hardware_access\":false"))
                snprintf(daemon_text,sizeof(daemon_text),"API active - modem materiel non integre");
            else snprintf(daemon_text,sizeof(daemon_text),"Reponse du service recue");
            apn_status(apn_state,sizeof(apn_state),apn,sizeof(apn),apn_auth,sizeof(apn_auth));
            data_status(registration,sizeof(registration),technology,sizeof(technology),session_state,sizeof(session_state),ipv4,sizeof(ipv4),ipv6,sizeof(ipv6));
            radio_status(radio_registration,sizeof(radio_registration),radio_technology,sizeof(radio_technology),radio_plmn,sizeof(radio_plmn),radio_source,sizeof(radio_source),radio_operator,sizeof(radio_operator),radio_signal,sizeof(radio_signal));
            snprintf(radio_detail,sizeof(radio_detail),"Operateur : %s - RAT : %s - Signal : %s - PLMN : %s",radio_operator,radio_technology,radio_signal,radio_plmn);
            if (strcmp(radio_signal,"--") != 0)
                snprintf(radio_signal_detail,sizeof(radio_signal_detail),"Signal : %s%%",radio_signal);
            else
                snprintf(radio_signal_detail,sizeof(radio_signal_detail),"Signal : non disponible");
            snprintf(radio_source_detail,sizeof(radio_source_detail),"Source radio : %s",radio_source);
            data_backend_available=data_control_status(data_control,sizeof(data_control));
            sim_status(sim_state,sizeof(sim_state),sim_source,sizeof(sim_source),
                        sim_hardware,sizeof(sim_hardware),runtime_binder,sizeof(runtime_binder),
                        runtime_ipc,sizeof(runtime_ipc),sim_detect,sizeof(sim_detect));
            refresh=SDL_GetTicks();
        }
        rect(ren,0,0,w,h,12,19,30);
        rect(ren,0,0,w,104,18,28,43);
        label(ren,font,"7Ktel",24,16,180,white);
        label(ren,font,"CONNECTIVITE MOBILE",26,60,w-52,muted);
        rect(ren,w-22,24,10,10,daemon_ok?65:205,daemon_ok?190:85,daemon_ok?125:85);
        if(current==HOME) {
            label(ren,font,"Vue generale",22,130,w-44,white);
            card(ren,font,22,176,(w-58)/2,148,"SERVICE 7KTEL",daemon_ok?"Disponible":"Indisponible",daemon_ok?"API locale repond":"Socket daemon inaccessible");
            card(ren,font,36+(w-58)/2,176,(w-58)/2,148,"CARTE SIM",sim_detect[0]=='1'?"Valeur sysfs : 1":(sim_detect[0]=='0'?"Valeur sysfs : 0":"Signal inconnu"), "Lecture sysfs brute - polarite a confirmer");
            card(ren,font,22,340,(w-58)/2,148,"INTERFACE MOBILE",ifname,state);
            card(ren,font,36+(w-58)/2,340,(w-58)/2,148,"PORTEUSE",carrier,"Valeur sysfs carrier");
            card(ren,font,22,510,w-44,150,"RESEAU RADIO",radio_registration,radio_detail);
            label(ren,font,radio_signal_detail,40,642,w-80,muted);
            rect(ren,22,690,w-44,100,35,48,67);
            label(ren,font,daemon_text,40,710,w-80,muted);
            label(ren,font,radio_source_detail,40,748,w-80,muted);
        } else if(current==PHONE) {
            label(ren,font,"Telephone",22,130,w-44,white);
            rect(ren,22,180,w-44,112,27,43,64);
            label(ren,font,dial_number[0]?dial_number:"Saisir un numero",42,216,w-84,white);
            label(ren,font,"Toucher ici pour saisir au clavier",42,266,w-84,muted);
            { static const char *keys[12]={"1","2","3","4","5","6","7","8","9","*","0","#"}; int k;
              for(k=0;k<12;k++) { int col=k%3; int row=k/3; int bx=22+col*(w-44)/3; int bw=(w-44)/3-8; int by=470+row*135;
                rect(ren,bx+4,by,bw,112,35,52,73);
                label(ren,font,keys[k],bx+4,by+32,bw,white);
              }
            }
            rect(ren,22,1020,w-44,78,55,65,82);
            label(ren,font,"EFFACER LE DERNIER CHIFFRE",42,1044,w-84,white);
            rect(ren,22,1120,w-44,82,48,48,55);
            label(ren,font,"APPELS VOCAUX NON DISPONIBLES",42,1146,w-84,white);
            label(ren,font,"Backend d'appel non raccorde - aucun appel ne sera lance.",24,1220,w-48,muted);
        } else if(current==SMS) {
            label(ren,font,"Messages",22,130,w-44,white);
            rect(ren,22,190,w-44,112,27,43,64);
            label(ren,font,"DESTINATAIRE",40,202,w-80,muted);
            label(ren,font,sms_number[0]?sms_number:"Saisir le numero",40,244,w-80,white);
            rect(ren,22,350,w-44,500,27,43,64);
            label(ren,font,"MESSAGE",40,366,w-80,muted);
            label(ren,font,sms_body[0]?sms_body:"Saisir le texte du SMS",40,414,w-80,white);
            rect(ren,22,900,w-44,88,48,48,55);
            label(ren,font,"ENVOI SMS NON DISPONIBLE",42,930,w-84,white);
            label(ren,font,"Backend SMS non raccorde. Aucun message ne sera envoye.",24,1020,w-48,muted);
            label(ren,font,"Toucher destinataire ou message puis saisir au clavier.",24,1080,w-48,muted);
        } else if(current==DATA) {
            label(ren,font,"Gestion des donnees mobiles",22,130,w-44,white);
            card(ren,font,22,178,w-44,142,"SESSION MOBILE",session_state,"Etat fourni par le service 7Ktel");
            card(ren,font,22,336,w-44,142,"INTERFACE RESEAU",ifname,state);
            label(ren,font,"Reseau:",22,480,130,muted); label(ren,font,registration,160,480,w-182,white);
            label(ren,font,"Technologie:",22,520,130,muted); label(ren,font,technology,160,520,w-182,white);
            card(ren,font,22,560,w-44,142,"TRAFIC RESEAU CUMULE",traffic_value,traffic_detail);
            card(ren,font,22,720,w-44,142,"PROFIL APN",apn,apn_state);
            label(ren,font,"Authentification:",22,880,210,muted);
            label(ren,font,apn_auth,240,880,w-262,white);
            label(ren,font,"Porteur detecte:",22,920,180,muted);
            label(ren,font,carrier,205,920,w-227,white);
            label(ren,font,"IPv4:",22,960,100,muted); label(ren,font,ipv4,130,960,w-152,white);
            label(ren,font,"IPv6:",22,1000,100,muted); label(ren,font,ipv6,130,1000,w-152,white);
            rect(ren,22,1080,w-44,78,
                 data_backend_available?35:48,
                 data_backend_available?105:48,
                 data_backend_available?75:67);
            label(ren,font,
                  strcmp(data_control,"enabled")==0?"DESACTIVER LES DONNEES":
                  (data_backend_available &&
                   (strcmp(data_control,"disabled")==0 || strcmp(data_control,"enabled")==0)
                   ?"ACTIVER LES DONNEES":"DONNEES INDISPONIBLES"),
                  42,1100,w-84,white);
            label(ren,font,
                  strcmp(data_control,"enabled")==0?"Etat confirme: active":
                  (strcmp(data_control,"disabled")==0?"Etat confirme: desactive":"Backend materiel non disponible"),
                  42,1130,w-84,muted);
            if(data_control_message[0])
                label(ren,font,data_control_message,24,1164,w-48,white);
            rect(ren,22,1200,w-44,78,35,82,115);
            label(ren,font,"MODIFIER LE PROFIL APN",42,1224,w-84,white);
        } else if(current==APN_EDIT) {
            label(ren,font,"Configuration du profil APN",22,130,w-44,white);
            card(ren,font,22,190,w-44,112,"NOM DU PROFIL",edit_name[0]?edit_name:"Saisir le nom","Toucher pour saisir");
            card(ren,font,22,320,w-44,112,"POINT D'ACCES APN",edit_apn[0]?edit_apn:"Saisir l'APN","Toucher pour saisir");
            card(ren,font,22,450,w-44,112,"IDENTIFIANT",edit_user[0]?edit_user:"Optionnel","Toucher pour saisir");
            { char mask[KTEL_APN_PASSWORD_MAX+1u]; size_t n=strlen(edit_password),k;
              for(k=0;k<n;k++) mask[k]='*'; mask[n]='\0';
              card(ren,font,22,580,w-44,112,"MOT DE PASSE",n?mask:"Optionnel","Saisie masquee"); }
            rect(ren,22,840,w-44,72,35,48,67);
            label(ren,font,"Authentification",40,862,220,muted);
            label(ren,font,ktel_apn_auth_name(edit_auth),300,862,w-340,white);
            label(ren,font,"Toucher pour changer le type",24,920,w-48,muted);
            rect(ren,22,1050,w-44,78,35,105,75);
            label(ren,font,"ENREGISTRER LE PROFIL",42,1074,w-84,white);
            rect(ren,22,1170,w-44,70,55,65,82);
            label(ren,font,"ANNULER",42,1190,w-84,white);
            if(edit_message[0]) label(ren,font,edit_message,24,1280,w-48,white);
            label(ren,font,"Enregistrer ne connecte pas la 4G.",24,1340,w-48,muted);
        } else if(current==SIM) {
            label(ren,font,"Carte SIM",22,130,w-44,white);
            rect(ren,22,184,w-44,210,27,43,64);
            rect(ren,44,208,66,48,52,86,117);
            label(ren,font,"SIM 1",130,210,w-174,muted);
            label(ren,font,ktel_sim_ui_label(sim_state),44,278,w-88,white);
            label(ren,font,sim_detect[0] == '1' ? "Signal materiel brut : 1" :
                  (sim_detect[0] == '0' ? "Signal materiel brut : 0" : "Signal ds_detect indisponible"),44,338,w-88,muted);
            label(ren,font,"INFORMATIONS DE LA CARTE",22,430,w-44,white);
            card(ren,font,22,478,w-44,126,"ETAT",ktel_sim_ui_label(sim_state),
                 "Etat communique par le service 7Ktel");
            card(ren,font,22,620,w-44,126,"SIGNAL SYSFS",
                 sim_detect[0] == '1' ? "Valeur 1" :
                 (sim_detect[0] == '0' ? "Valeur 0" : "Indisponible"),
                 "A205W : 1 inseree, 0 absente");
            rect(ren,22,790,w-44,90,35,82,115);
            label(ren,font,"ACTUALISER L'ETAT DE LA CARTE SIM",42,818,w-84,white);
            label(ren,font,sim_test_message,22,910,w-44,muted);
            label(ren,font,"Detection physique A205W : 1 = inseree, 0 = absente.",22,982,w-44,muted);
        } else {
            label(ren,font,"Reglages",22,130,w-44,white);
            card(ren,font,22,184,w-44,140,"VERSION","0.4.0","Interface SDL2 tactile");
            card(ren,font,22,340,w-44,140,"ENTREES","Tactile + clavier","Fleches gauche/droite, Echap");
        }
        rect(ren,0,h-92,w,92,18,28,43);
        { const char *tabs[4]={"Accueil","Reseau","SIM","Reglages"}; int i;
          for(i=0;i<4;i++) label(ren,font,tabs[i],i*w/4+4,h-58,w/4-8,
            current==nav_pages[i]?(SDL_Color){105,190,255,255}:muted); }
        SDL_RenderPresent(ren); SDL_Delay(30);
    }
    TTF_CloseFont(font); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win);
    TTF_Quit(); SDL_Quit(); return 0;
}
