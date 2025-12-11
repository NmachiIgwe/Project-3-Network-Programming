#include "server.h"

int chat_serv_sock_fd; // server socket

/////////////////////////////////////////////
// Reader–writer lock globals

int numReaders = 0; // keep count of the number of readers

pthread_mutex_t mutex   = PTHREAD_MUTEX_INITIALIZER;  // reader count lock
pthread_mutex_t rw_lock = PTHREAD_MUTEX_INITIALIZER;  // read/write lock

/////////////////////////////////////////////

const char *server_MOTD = "Thanks for connecting to the BisonChat Server.\n\nchat>";

struct node *head = NULL;

// minimal room list
char rooms[MAX_ROOMS][30];
int room_count = 0;

static void add_room_if_missing(const char *name) {
    // writer must already hold rw_lock if called from multi-threaded context
    for (int i = 0; i < room_count; i++) {
        if (strcmp(rooms[i], name) == 0) {
            return;
        }
    }
    if (room_count < MAX_ROOMS) {
        strncpy(rooms[room_count], name, sizeof(rooms[room_count]) - 1);
        rooms[room_count][sizeof(rooms[room_count]) - 1] = '\0';
        room_count++;
    }
}

int main(int argc, char **argv) {

   signal(SIGINT, sigintHandler);
    
   //////////////////////////////////////////////////////
   // create the default room for all clients to join when 
   // initially connecting
   //////////////////////////////////////////////////////
   pthread_mutex_lock(&rw_lock);
   add_room_if_missing(DEFAULT_ROOM);
   pthread_mutex_unlock(&rw_lock);

   // Open server socket
   chat_serv_sock_fd = get_server_socket();

   // get ready to accept connections
   if(start_server(chat_serv_sock_fd, BACKLOG) == -1) {
      printf("start server error\n");
      exit(1);
   }
   
   printf("Server Launched! Listening on PORT: %d\n", PORT);
    
   // Main execution loop
   while(1) {
      int new_client = accept_client(chat_serv_sock_fd);
      if(new_client != -1) {
         pthread_t new_client_thread;

         // FIX: allocate client fd on heap so each thread gets its own copy
         int *client_sock = malloc(sizeof(int));
         if (!client_sock) {
             perror("malloc");
             close(new_client);
             continue;
         }
         *client_sock = new_client;

         pthread_create(&new_client_thread, NULL, client_receive, (void *) client_sock);
         pthread_detach(new_client_thread);
      }
   }

   close(chat_serv_sock_fd);
   return 0;
}

int get_server_socket() {
    int opt = TRUE;   
    int master_socket;
    struct sockaddr_in address; 
    
    // create a master socket  
    if( (master_socket = socket(AF_INET , SOCK_STREAM , 0)) == 0) {   
        perror("socket failed");   
        exit(EXIT_FAILURE);   
    }   
     
    // allow multiple connections  
    if( setsockopt(master_socket, SOL_SOCKET, SO_REUSEADDR, (char *)&opt,  
          sizeof(opt)) < 0 ) {   
        perror("setsockopt");   
        exit(EXIT_FAILURE);   
    }   
     
    address.sin_family = AF_INET;   
    address.sin_addr.s_addr = INADDR_ANY;   
    address.sin_port = htons(PORT);   
         
    // bind the socket
    if (bind(master_socket, (struct sockaddr *)&address, sizeof(address))<0) {   
        perror("bind failed");   
        exit(EXIT_FAILURE);   
    }   

    return master_socket;
}

int start_server(int serv_socket, int backlog) {
   int status = 0;
   if ((status = listen(serv_socket, backlog)) == -1) {
      printf("socket listen error\n");
   }
   return status;
}

int accept_client(int serv_sock) {
   int reply_sock_fd = -1;
   socklen_t sin_size = sizeof(struct sockaddr_storage);
   struct sockaddr_storage client_addr;

   if ((reply_sock_fd = accept(serv_sock,(struct sockaddr *)&client_addr, &sin_size)) == -1) {
      printf("socket accept error\n");
   }
   return reply_sock_fd;
}

/* Handle SIGINT (CTRL+C) */
void sigintHandler(int sig_num) {
   printf("Error:Forced Exit.\n");

   //////////////////////////////////////////////////////////
   // Closing client sockets and freeing memory from user list
   //////////////////////////////////////////////////////////

   pthread_mutex_lock(&rw_lock);

   struct node *current = head;
   while (current != NULL) {
       close(current->socket);
       current = current->next;
   }
   freeUserList(head);
   head = NULL;

   pthread_mutex_unlock(&rw_lock);

   printf("--------CLOSING ACTIVE USERS--------\n");

   close(chat_serv_sock_fd);
   exit(0);
}
