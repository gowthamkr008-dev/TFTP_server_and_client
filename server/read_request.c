#include "common.h"

static int send_data(server_data *s, packet *p, int block_no)
{
  packet ack;
  for (int i = 0; i < 5; i++)
  {
    printf("data sent\n");
    sendto(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in));
    s->addr_size = sizeof(s->sock_addr_in);

    while (recvfrom(s->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&s->client_addr_in, &s->addr_size) > 0)
    {
      if (ack.oper_code == ACK && ack.ack.rec_pack_no == block_no)
      {
        return ack.ack.status == SUCCESS ? SUCCESS : FAILURE;
      }
    }
  }
  printf("no replay from client\n");
  return FAILURE;
}

int read_request(server_data *s, packet *p)
{
  int fd;
  printf("request file from the serve : %s\n", p->req_fil.fname);

  char fname[150];
  // strcpy(fname,p->req_fil.fname);
  int mode = p->req_fil.mode;
  packet ack;
  fd = open(p->req_fil.fname, O_RDONLY);
  if (fd == -1)
  {
    perror("error ");
    p->oper_code = ACK;
    p->ack.status = FAILURE;
    strcpy(p->ack.msg, "error : No such file or directory");
    printf("ack msg sent\n");
    return FAILURE;
  }
  else
  {
    ack.oper_code = ACK;
    printf("file opened\n");
    ack.ack.status = SUCCESS;
    sendto(s->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in));
    printf("ack sent\n");
    printf("start reading..\n");
  }
  s->addr_size = sizeof(s->client_addr_in);
  recvfrom(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, &s->addr_size);
  printf("mode msg req receive\n");
  if (p->oper_code == REQUEST)
  {
    fstat(fd, &p->req_fil.st);
    printf("mode %o\n", p->req_fil.st.st_mode);
    sendto(s->sock_fd, p, sizeof(*p), 0, (struct sockaddr *)&s->client_addr_in, sizeof(s->client_addr_in));
    printf("req msg send");
  }

  // printf("mode %d\n",mode);

  packet dat;
  dat.oper_code = DATA;
  int block_no, retries, n;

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
        printf("transfer file fail\n");
        return FAILURE;
      }
      if (n == 0)
      {
        printf("file sent\n");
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
        printf("transfer file fail\n");
        return FAILURE;
      }
      if (n == 0)
      {
        printf("file sent\n");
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
      // n = read(fd, dat.data_pack.data, 512);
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
        printf("transfer file fail\n");
        return FAILURE;
      }
      if (n == 0)
      {
        printf("file sent\n");
      }
      block_no++;
    } while (n > 0);
  }

  close(fd);
}