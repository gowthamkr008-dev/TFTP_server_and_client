#include "common.h"

int valid_argument(int argc, char *argv[])
{

  int count = 0, i = 0;
  while (argv[1][i] != '\0') // check the proper ip address or not
  {
    if (argv[1][i] == '.' && isdigit(argv[1][i + 1]) && i != 0)
    {
      count++;
    }
    else if (!isdigit(argv[1][i]) && argv[1][i] != '.')
    {
      printf("Invalid IP address\n");
      return FAILURE;
    }
    else if (!isdigit(argv[1][i]))
    {
      printf("Invalid IP address\n");
      return FAILURE;
    }
    i++;
  }

  if (count != 3) // the dot is more or less than the 3 is the ip address is invalid
  {
    printf("Invalid IP address\n");
    return FAILURE;
  }
  int port = atoi(argv[2]);
  if (port < 1024 || port > 65525) // check the port number is in the range
  {
    printf("Invalid Port %d \n", port);
    return FAILURE;
  }
  return SUCCESS;
}