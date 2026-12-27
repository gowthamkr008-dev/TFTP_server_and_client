#include "common.h"

int connection_status;

//client
int main()
{
  int choice;
  connection_status = NOT_CONNECTED;
  char *menu = "menu\n1.Connect\n2.Put\n3.Get\n4.Disconnect from the server\n5.exit\n";

  int socket_fd;

  server_data serv;
  packet pack;

  do
  {
    printf("%sEnter a choice: ", menu);
    scanf("%d", &choice);
    while (getchar() != '\n');

    switch (choice)
    {
    case 1:
    { // connection request
      if (connection_status == NOT_CONNECTED)
      {
        if (connect_to_server(&serv, &pack) == SUCCESS)
        {
          printf("Server Conncted\n");
        }
        else
        {
          printf("Server Not connected\n");
        }
      }
      else
      {
        printf("Server is already connected\n");
      }
    }
    break;

    case 2:
    {
      if (connection_status == CONNECTED)
      {
        if(put(&serv, &pack) == FAILURE){
          printf("server writing fail \n");
        }
      }
      else
      {
        printf("server is not connected\n");
      }
    }
    break;

    case 3:
    {
      if (connection_status == CONNECTED)
      {
        if(get(&serv, &pack) == FAILURE){
          printf("server reading fail\n");
        }
      }
      else
      {
        printf("server is not connected\n");
      }
    }
    break;

      break;

    case 4:
      if (connection_status == CONNECTED)
      {
        close(serv.sock_fd);
        serv.sock_fd = -1;
        connection_status = NOT_CONNECTED;
      }
      else
      {
        printf("server is not connected\n");
      }
      break;

    case 5:
    {
      printf("tata! bye ");
      printf("👋");
      break;
    }
    case 6:
      if (testing_server(&serv, &pack) == SUCCESS)
      {
        printf("Server succesfully\n");
      }
      else
      {
        printf("Server fail to communicate\n");
      }

      break;

    default:
      printf("Invalid choice\n");
      break;
    }

    printf("\n");
  } while (choice != 5);

  return 0;
}