#include <stdio.h>
#include <string.h>
int main(void){
  const char* line = "600,300,200,1,0,200,0,600,300,900,300";
  char copy[256]; strncpy(copy,line,255); copy[255]=0;
  char* t = strtok(copy,",");
  while(t){ printf("[%s]\n", t); t = strtok(NULL,","); }
  return 0;
}
