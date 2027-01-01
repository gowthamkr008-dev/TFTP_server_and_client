#include "common.h"

static int send_data(server_data *s, packet *p, unsigned long int block_no)
{
  struct timeval none = {3, 0};
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none)); // set the time for thereceive msg

  packet ack;
  for (int i = 0; i < 5; i++)
  {
    printf(BRIGHT_BLUE "Data send %ld \n" RESET, block_no);
    sendto(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in));
    s->addr_size = sizeof(s->client_addr_in);

    while (recvfrom(s->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&s->client_addr_in, &s->addr_size) > 0)
    {
      if (ack.oper_code == ACK && ack.ack.rec_pack_no == block_no)
      {
        return ack.ack.status == SUCCESS ? SUCCESS : FAILURE;
      }
    }
  }
  printf(BRIGHT_RED "No replay from the client\n" RESET);
  return FAILURE;
}

int read_request(server_data *s, packet *p)
{

  struct timeval none = {2, 0};
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none)); // set the time for thereceive msg

  int fd;
  unsigned long int block_no, retries;
  int n;

  // printf("request file from the Client : %s\n", p->req_fil.fname);

  char fname[150];
  int mode = p->req_fil.mode;
  packet ack;
  fd = open(p->req_fil.fname, O_RDONLY); // open the file in read mode
  if (fd == -1)
  {
    perror(BRIGHT_RED "Error :  " RESET);
    p->oper_code = ACK;
    p->ack.status = FAILURE;
    strcpy(p->ack.msg, "error : No such file or directory");
    goto error;
  }
  else
  {
    ack.oper_code = ACK;
    ack.ack.status = SUCCESS;
    sendto(s->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in)); // send the ack msg to the client
    printf(PINK "start reading..\n" RESET);
  }
  s->addr_size = sizeof(s->client_addr_in);
  recvfrom(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, &s->addr_size); // receive the packet from the client
  if (p->oper_code == REQUEST)
  {

    if (fstat(fd, &p->req_fil.st) < 0)
      perror(BRIGHT_RED "fstat " RESET);
    sendto(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in)); // sent the mode request
  }

  packet dat;
  dat.oper_code = DATA;

  if (mode == NORMAL) // read as the normal mode
  {
    block_no = 1, retries = 0, n;
    do
    {
      dat.oper_code = DATA;
      n = read(fd, dat.data_pack.data, 512); // read the 512 byte from the file
      if (n < 0)
      {
        perror(BRIGHT_RED "Read :" RESET);
        break;
      }
      dat.data_pack.pack_no = block_no;
      dat.data_pack.n_byte = n;
      if (send_data(s, &dat, block_no) != SUCCESS) // sent the data
      {
        printf(BRIGHT_RED "Transfer file fail\n" RESET);
        close(fd);
        goto error;
      }
      block_no++;
    } while (n > 0);
  }
  else if (mode == OCTET) // read 1 byte send pack then send to client
  {
    block_no = 1, retries = 0, n;
    do
    {
      dat.oper_code = DATA;
      n = read(fd, dat.data_pack.data, 1); // read the 1 byte
      if (n < 0)
      {
        perror("Read :");
        break;
      }
      dat.data_pack.pack_no = block_no;
      dat.data_pack.n_byte = n;
      if (send_data(s, &dat, block_no) != SUCCESS) // send the data to client
      {
        printf(BRIGHT_RED "Transfer file fail\n" RESET);
        close(fd);

        goto error;
      }

      block_no++;
    } while (n > 0);
  }
  else if (mode == NETASCII) // read as a netascii mode
  {
    block_no = 1, retries = 0, n;

    do
    {
      dat.oper_code = DATA;
      char ch;
      n = 0;
      while (n < 511 && read(fd, &ch, 1) == 1) // read the every time in byte by byte
      {
        if (ch == '\n')
        {
          dat.data_pack.data[n++] = '\r';
        }
        dat.data_pack.data[n++] = ch;
      }

      if (n < 0)
      {
        perror(BRIGHT_RED "Read : " RESET);
        break;
      }
      dat.data_pack.pack_no = block_no;
      dat.data_pack.n_byte = n;
      if (send_data(s, &dat, block_no) != SUCCESS) // send the packet data
      {
        printf(BRIGHT_RED "Transfer file fail\n" RESET);
        close(fd);

        goto error;
      }

      block_no++;
    } while (n > 0);
  }

  close(fd); // on success reset the timer
  none.tv_sec = 0;
  none.tv_usec = 0;
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));
  return SUCCESS;

error: // error reset the timer
  none.tv_sec = 0;
  none.tv_usec = 0;
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));
  return FAILURE;
}

/*
  if (n == 0)
      {
        printf("File send\n");
      }
*/