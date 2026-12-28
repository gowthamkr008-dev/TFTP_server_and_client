#include "common.h"

extern int pack_no;

int write_request(server_data *serv, packet *pac)
{

  printf("file name %s\n", pac->req_fil.fname);
  printf("mode of writing %d\n", pac->req_fil.mode);
  int r_mode = pac->req_fil.mode;
  int fd;
  fd = open(pac->req_fil.fname, O_CREAT | O_EXCL | O_WRONLY, 0666);
  if (fd == -1)
  {
    if (errno == EEXIST)
    {
      fd = open(pac->req_fil.fname, O_TRUNC | O_WRONLY, 0666);
    }
    else
    {
      perror("Error ");
      return FAILURE;
    }
  }

  fchmod(fd, pac->req_fil.st.st_mode & 0777);

  struct timeval none = {0, 0};
  setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));

  printf("ack msg sent for the writing request\n");

  packet ack = {0};
  ack.oper_code = ACK;
  ack.ack.status = SUCCESS;

  int expected = 1, replay_block_no = 0, retries = 0;
 

  while (1)
  {
    printf("start writing\n");
    ack.ack.rec_pack_no = replay_block_no;
    sendto(serv->sock_fd, &ack, sizeof(ack), 0,(struct sockaddr *)&serv->client_addr_in,sizeof(serv->client_addr_in));
    printf("data sent\n");

    serv->addr_size = sizeof(serv->client_addr_in);

    if (recvfrom(serv->sock_fd, pac, sizeof(*pac), 0,(struct sockaddr *)&serv->client_addr_in,&serv->addr_size) < 0)
    {
      if (++retries == 5)
      {
        printf("request timeout\n");
        close(fd);
        return FAILURE;
      }
      continue;
    }
    else
    {
      printf("data receive\n");
    }
    retries = 0;

    if (pac->oper_code != DATA || pac->data_pack.pack_no != expected)
    {
      continue;
    }
    int n = pac->data_pack.n_byte;

    if (r_mode != NETASCII)
    {
      if (n > 0 && write(fd, pac->data_pack.data, n) != n)
      {
        perror("error : ");
        close(fd);
        return FAILURE;
      }
    }
    else if (r_mode == NETASCII)
    {
      int i = 0;
      for (i = 0; i < n; i++)
      {
        if (pac->data_pack.data[i] == '\r' && pac->data_pack.data[i + 1] == '\n')
        {
          continue;
        }

        if (write(fd, &pac->data_pack.data[i], 1) != 1)
        {
          perror("error ");
          close(fd);
          return FAILURE;
        }
      }
    }
    replay_block_no = expected++;

    if (n == 0)
    {
      ack.ack.rec_pack_no = replay_block_no;
      sendto(serv->sock_fd, &ack, sizeof(ack), 0,(struct sockaddr *)&serv->client_addr_in,sizeof(serv->client_addr_in));

      break;
    }
  }

  close(fd);
  return SUCCESS;
}