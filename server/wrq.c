#include "common.h"

extern int pack_no;

int write_request(server_data *serv, packet *pac)
{
  struct timeval none = {3, 0}; /* 0 means wait forever */
  setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));

  printf("file name %s\n", pac->req_fil.fname);
  printf("mode of writing %d\n", pac->req_fil.mode);
  int r_mode = pac->req_fil.mode;
  int fd;
  remove(pac->req_fil.fname);

  fd = open(pac->req_fil.fname, O_CREAT | O_EXCL | O_WRONLY, 0666);
  if (fd == -1)
  {
    if (errno == EEXIST)
    {
      // fd = open(pac->req_fil.fname, O_TRUNC | O_WRONLY, 0666);
      if (fd == -1 && errno == EACCES)
      {
        if (chmod(pac->req_fil.fname, 0644) == 0) /* make it writable */
          fd = open(pac->req_fil.fname, O_TRUNC | O_WRONLY);
      }
      else
      {
        perror("error ");
        goto error;
      }
    }
    else
    {
      perror("Error ");
      goto error;
    }
  }

  // fchmod(fd, pac->req_fil.st.st_mode);

  fchmod(fd, (pac->req_fil.st.st_mode & 0777));

  printf("ack msg sent for the writing request\n");

  packet ack = {0};
  ack.oper_code = ACK;
  ack.ack.status = SUCCESS;

  unsigned long int expected = 1, replay_block_no = 0, retries = 0;

  printf("loop get started\n");

  while (1)
  {
    printf("start writing\n");
    ack.oper_code = ACK;
    ack.ack.status = SUCCESS;
    ack.ack.rec_pack_no = replay_block_no;
    sendto(serv->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&serv->client_addr_in, sizeof(serv->client_addr_in));
    serv->addr_size = sizeof(serv->client_addr_in);

    if (recvfrom(serv->sock_fd, pac, sizeof(*pac), 0, (struct sockaddr *)&serv->client_addr_in, &serv->addr_size) < 0)
    {
      if (++retries == 5)
      {
        printf("Retry fails\n");
        close(fd);
        goto error;
      }
      continue;
    }
    else
    {
      printf("data receive %ld\n", pac->data_pack.pack_no);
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
        goto error;
      }
    }
    else if (r_mode == NETASCII)
    {
      int i = 0;
      for (i = 0; i < n; i++)
      {
        if (i + 1 < n && pac->data_pack.data[i] == '\r' && pac->data_pack.data[i + 1] == '\n')
        {
          continue;
        }

        if (write(fd, &pac->data_pack.data[i], 1) != 1)
        {
          perror("error ");
          close(fd);
          goto error;
        }
      }
    }
    replay_block_no = expected++;

    if (n == 0)
    {
      ack.ack.rec_pack_no = replay_block_no;
      sendto(serv->sock_fd, &ack, sizeof(ack), 0, (struct sockaddr *)&serv->client_addr_in, sizeof(serv->client_addr_in));
      break;
    }
  }

  close(fd);
  none.tv_sec = 0;
  none.tv_usec = 0;
  setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));
  printf("File writing Succesfully\n");
  return SUCCESS;

error:
  none.tv_sec = 0;
  none.tv_usec = 0;
  setsockopt(serv->sock_fd, SOL_SOCKET, SO_RCVTIMEO, &none, sizeof(none));
  return FAILURE;
}