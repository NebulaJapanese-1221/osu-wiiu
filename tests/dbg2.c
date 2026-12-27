#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static int parse_xy(const char* s, int* x, int* y) {
    char* end;
    long vx = strtol(s, &end, 10);
    if (end == s) return -1;
    if (*end != ',') return -1;
    long vy = strtol(end + 1, &end, 10);
    if (end == s) return -1;
    if (*end != '\0' && *end != ' ' && *end != '/') return -1;
    *x = (int)vx; *y = (int)vy; return 0;
}
int main(void){
  const char* line = "600,300,200,1,0,200,0,600,300,900,300";
  char copy[256]; strncpy(copy,line,255); copy[255]=0;
  char* tok = strtok(copy,",");
  int x,y;
  tok=strtok(NULL,","); x=atoi(tok);
  tok=strtok(NULL,","); y=atoi(tok);
  tok=strtok(NULL,","); /* time */
  tok=strtok(NULL,","); int type=atoi(tok);
  tok=strtok(NULL,","); /* hitsound */
  tok=strtok(NULL,","); double dur=atof(tok);
  tok=strtok(NULL,","); /* slideID */
  int pc=0;
  while(tok && pc<64){
    if(parse_xy(tok,&x,&y)==0) pc++;
    tok=strtok(NULL,",");
  }
  printf("dur=%f type=%d points=%d\n", dur, type, pc);
  return 0;
}
