#include "common.h"

void print_line(int n, char ch)
{
  if (ch == 'u')
    printf("\n");
  for (int i = 0; i < n; i++)
  {
    printf(MAGENTA"="RESET);
  }
  if(ch == 'd'){
    printf("\n");
  }

}