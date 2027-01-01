#ifndef TFTP
#define TFTP
// check the put in netascii mode
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

typedef struct packet
{

  int oper_code;
  union
  {
    struct conn_req
    {
      char reqdata[50];
    } conn_req;
    struct request_file
    {
      char fname[150];
      struct stat st;
      int mode;
    } req_fil;

    struct data
    {
      char data[513];
      unsigned long int pack_no;
      int n_byte;
    } data_pack;
    struct ack
    {
      int status;
      int rec_pack_no;
      char msg[100];
    } ack;
  };
} packet;

typedef struct server_pac
{
  struct sockaddr_in sock_addr_in;
  socklen_t addr_size;
  int sock_fd;
  char ip[50];
  int port_no;
} server_data;

typedef enum
{
  RRQ = 15,
  WRQ,
  DATA,
  ACK,
  TESTING,
  CONNECT,
  REQUEST,
  START_R,
  ERROR
} op_code;

typedef enum
{
  NORMAL = 1,
  OCTET = 2,
  NETASCII = 3
} mode;

#define SUCCESS 0
#define FAILURE -1

#define CONNECTED 4
#define NOT_CONNECTED 5


// #define PEACOCK "\x1b[38;2;0;164;180m"
// #define BRIGHT_VIOLET "\x1b[38;5;171m"
// #define BRIGHT_RED "\x1b[91m"
// #define BRIGHT_GREEN "\x1b[92m"
// #define BRIGHT_YELLOW "\x1b[93m" // tata
// #define BRIGHT_BLUE "\x1b[94m"
// #define BRIGHT_MAGENTA "\x1b[95m"


// #define OLIVE_MAX "\x1b[38;2;255;255;0m"
// #define ORANGE "\x1b[38;5;208m"
// #define PINK "\x1b[38;5;205m"
// #define PURPLE "\x1b[38;5;129m"
// #define TEAL "\x1b[38;5;30m"

// #define BROWN "\x1b[38;5;130m"
// #define GOLD "\x1b[38;5;220m"

// #define RESET "\x1b[0m"
// #define BLUE "\x1b[34m"
#define PEACOCK        "\x1b[38;2;0;232;255m"
#define BRIGHT_VIOLET  "\x1b[38;2;215;95;255m"
#define BRIGHT_RED     "\x1b[38;2;255;0;0m"
#define BRIGHT_GREEN   "\x1b[38;2;0;255;0m"
#define BRIGHT_YELLOW  "\x1b[38;2;255;255;0m" // tata
#define BRIGHT_BLUE    "\x1b[38;2;0;0;255m"
#define BRIGHT_MAGENTA "\x1b[38;2;255;0;255m"

#define OLIVE_MAX      "\x1b[38;2;255;255;0m"
#define ORANGE         "\x1b[38;2;255;135;0m"
#define PINK           "\x1b[38;2;255;95;175m"
#define PURPLE         "\x1b[38;2;175;0;255m"
#define TEAL           "\x1b[38;2;0;255;255m"

#define BROWN          "\x1b[38;2;255;138;0m"
#define GOLD           "\x1b[38;2;255;215;0m"

#define RESET          "\x1b[0m"
#define BLUE           "\x1b[38;2;0;0;255m"
int connect_to_server(server_data *serv, packet *p);
int put(server_data *ser, packet *p);
int testing_server(server_data *serv, packet *pack);
int get(server_data *serv, packet *pac);
void print_line(int n, char ch);

// void test_server( server_data * serv,struct packet *pack);

#endif

/*

check both octet

*/
