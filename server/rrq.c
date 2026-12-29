#include "common.h"

static int send_data(server_data *s, packet *p, unsigned long int block_no)
{
  struct timeval none = {3, 0}; /* 0 means wait forever */
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));

  packet ack;
  for (int i = 0; i < 5; i++)
  {
    printf("Data send %ld \n", block_no);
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
  printf("No replay from the client\n");
  return FAILURE;
}

int read_request(server_data *s, packet *p)
{

  struct timeval none = {3, 0}; /* 0 means wait forever */
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));

  int fd;
  unsigned long int block_no, retries;
  int n;

  // printf("request file from the Client : %s\n", p->req_fil.fname);

  char fname[150];
  int mode = p->req_fil.mode;
  packet ack;
  fd = open(p->req_fil.fname, O_RDONLY);
  if (fd == -1)
  {
    perror("Error :  ");
    p->oper_code = ACK;
    p->ack.status = FAILURE;
    strcpy(p->ack.msg, "error : No such file or directory");
    // printf("ack msg sent\n");
    // return FAILURE;
    goto error;
  }
  else
  {
    ack.oper_code = ACK;
    ack.ack.status = SUCCESS;
    sendto(s->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in));
    printf("start reading..\n");
  }
  s->addr_size = sizeof(s->client_addr_in);
  recvfrom(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, &s->addr_size);
  if (p->oper_code == REQUEST)
  {
    // fstat(fd, &p->req_fil.st);

    if (fstat(fd, &p->req_fil.st) < 0)
      perror("fstat");
    printf("sending mode = %o\n", p->req_fil.st.st_mode);

    printf("mode %o\n", p->req_fil.st.st_mode);
    sendto(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in));
  }

  packet dat;
  dat.oper_code = DATA;

  if (mode == NORMAL)
  {
    block_no = 1, retries = 0, n;
    do
    {
      dat.oper_code = DATA;
      n = read(fd, dat.data_pack.data, 512);
      if (n < 0)
      {
        perror("Read :");
        break;
      }
      dat.data_pack.pack_no = block_no;
      dat.data_pack.n_byte = n;
      if (send_data(s, &dat, block_no) != SUCCESS)
      {
        printf("Transfer file fail\n");
        close(fd);
        goto error;

        // return FAILURE;
      }
      if (n == 0)
      {
        printf("File send\n");
      }
      block_no++;
    } while (n > 0);
  }
  else if (mode == OCTET)
  {
    block_no = 1, retries = 0, n;
    do
    {
      dat.oper_code = DATA;
      n = read(fd, dat.data_pack.data, 1);
      if (n < 0)
      {
        perror("Read :");
        break;
      }
      dat.data_pack.pack_no = block_no;
      dat.data_pack.n_byte = n;
      if (send_data(s, &dat, block_no) != SUCCESS)
      {
        printf("Transfer file fail\n");
        close(fd);

        goto error;
        // return FAILURE;
      }
      if (n == 0)
      {
        printf("File send\n");
      }
      block_no++;
    } while (n > 0);
  }
  else if (mode == NETASCII)
  {
    block_no = 1, retries = 0, n;

    do
    {
      dat.oper_code = DATA;
      char ch;
      n = 0;
      while (n < 511 && read(fd, &ch, 1) == 1)
      {
        if (ch == '\n')
        {
          dat.data_pack.data[n++] = '\r';
        }
        dat.data_pack.data[n++] = ch;
      }

      if (n < 0)
      {
        perror("Read :");
        break;
      }
      dat.data_pack.pack_no = block_no;
      dat.data_pack.n_byte = n;
      if (send_data(s, &dat, block_no) != SUCCESS)
      {
        printf("Transfer file fail\n");
        close(fd);

        goto error;
        // return FAILURE;
      }
      if (n == 0)
      {
        printf("file send\n");
      }
      block_no++;
    } while (n > 0);
  }

  close(fd);
  none.tv_sec = 0;
  none.tv_usec = 0; /* 0 means wait forever */
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));

  return SUCCESS;

error:
  none.tv_sec = 0;
  none.tv_usec = 0; /* 0 means wait forever */
  setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));
  return FAILURE;
}