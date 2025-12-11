#include "server.h"

extern int numReaders;
extern pthread_mutex_t rw_lock;
extern pthread_mutex_t mutex;

extern struct node *head;
extern const char *server_MOTD;

// rooms (defined in server.c)
extern char rooms[][30];
extern int room_count;

static void start_read(void) {
    pthread_mutex_lock(&mutex);
    numReaders++;
    if (numReaders == 1) {
        pthread_mutex_lock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

static void end_read(void) {
    pthread_mutex_lock(&mutex);
    numReaders--;
    if (numReaders == 0) {
        pthread_mutex_unlock(&rw_lock);
    }
    pthread_mutex_unlock(&mutex);
}

static char *trimwhitespace(char *str)
{
  char *end;

  while(isspace((unsigned char)*str)) str++;

  if(*str == 0)
    return str;

  end = str + strlen(str) - 1;
  while(end > str && isspace((unsigned char)*end)) end--;

  end[1] = '\0';

  return str;
}

static int room_exists(const char *name) {
    for (int i = 0; i < room_count; i++) {
        if (strcmp(rooms[i], name) == 0) return 1;
    }
    return 0;
}

static void add_room(const char *name) {
    if (room_exists(name)) return;
    if (room_count >= MAX_ROOMS) return;
    strncpy(rooms[room_count], name, sizeof(rooms[room_count]) - 1);
    rooms[room_count][sizeof(rooms[room_count]) - 1] = '\0';
    room_count++;
}

void *client_receive(void *ptr) {
   int client = *(int *) ptr;  // copy fd
   free(ptr);                  // free heap arg
  
   int received, i;
   char buffer[MAXBUFF], sbuffer[MAXBUFF];
   char tmpbuf[MAXBUFF];
   char cmd[MAXBUFF];
   char username[30];
   char *arguments[80];

   struct node *currentUser;

   // send motd
   send(client, server_MOTD, strlen(server_MOTD), 0);

   // create guest username and add to user list in default room
   sprintf(username, "guest%d", client);

   pthread_mutex_lock(&rw_lock);  // writer
   add_room(DEFAULT_ROOM);
   head = insertFirstU(head, client , username, DEFAULT_ROOM);
   pthread_mutex_unlock(&rw_lock);

   while (1) {
       
      if ((received = read(client , buffer, MAXBUFF)) > 0) {
      
            buffer[received] = '\0'; 
            strcpy(cmd, buffer);  
            strcpy(sbuffer, buffer);
         
            // tokenize
            arguments[0] = strtok(cmd, delimiters);
            i = 0;
            while (arguments[i] != NULL) {
               arguments[++i] = strtok(NULL, delimiters); 
               if (arguments[i-1])
                   arguments[i-1] = trimwhitespace(arguments[i-1]);
            } 

            if (arguments[0] == NULL) {
                sprintf(buffer, "chat>");
                send(client, buffer, strlen(buffer), 0);
                continue;
            }

            if (strcmp(arguments[0], "create") == 0) {
               if (arguments[1] == NULL) {
                   snprintf(buffer, sizeof(buffer),
                            "Usage: create <room>\nchat>");
               } else {
                   pthread_mutex_lock(&rw_lock);
                   add_room(arguments[1]);
                   pthread_mutex_unlock(&rw_lock);

                   snprintf(buffer, sizeof(buffer),
                            "Room '%s' created.\nchat>",
                            arguments[1]);
               }
               send(client , buffer , strlen(buffer) , 0 );
            }
            else if (strcmp(arguments[0], "join") == 0) {
               if (arguments[1] == NULL) {
                   snprintf(buffer, sizeof(buffer),
                            "Usage: join <room>\nchat>");
                   send(client, buffer, strlen(buffer), 0);
               } else {
                   pthread_mutex_lock(&rw_lock);
                   add_room(arguments[1]); // auto-create if missing
                   currentUser = findBySocket(head, client);
                   if (currentUser) {
                       strncpy(currentUser->room, arguments[1],
                               sizeof(currentUser->room) - 1);
                       currentUser->room[sizeof(currentUser->room)-1] = '\0';
                   }
                   pthread_mutex_unlock(&rw_lock);

                   snprintf(buffer, sizeof(buffer),
                            "Joined room '%s'.\nchat>",
                            arguments[1]);
                   send(client, buffer, strlen(buffer), 0);
               }
            }
            else if (strcmp(arguments[0], "leave") == 0) {
               pthread_mutex_lock(&rw_lock);
               currentUser = findBySocket(head, client);
               if (currentUser) {
                   // put back to Lobby
                   strncpy(currentUser->room, DEFAULT_ROOM,
                           sizeof(currentUser->room) - 1);
                   currentUser->room[sizeof(currentUser->room)-1] = '\0';
               }
               pthread_mutex_unlock(&rw_lock);

               snprintf(buffer, sizeof(buffer),
                        "Returned to '%s'.\nchat>",
                        DEFAULT_ROOM);
               send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "rooms") == 0) {
               buffer[0] = '\0';
               strcat(buffer, "Rooms:\n");

               start_read();
               for (int r = 0; r < room_count; r++) {
                   strcat(buffer, rooms[r]);
                   strcat(buffer, "\n");
               }
               end_read();

               strcat(buffer, "chat>");
               send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "users") == 0) {
               buffer[0] = '\0';
               strcat(buffer, "Users:\n");

               start_read();
               currentUser = head;
               while (currentUser != NULL) {
                   strcat(buffer, currentUser->username);
                   strcat(buffer, " [");
                   strcat(buffer, currentUser->room);
                   strcat(buffer, "]\n");
                   currentUser = currentUser->next;
               }
               end_read();

               strcat(buffer, "chat>");
               send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "login") == 0) {
               if (arguments[1] == NULL) {
                   snprintf(buffer, sizeof(buffer),
                            "Usage: login <username>\nchat>");
                   send(client, buffer, strlen(buffer), 0);
               } else {
                   pthread_mutex_lock(&rw_lock);
                   currentUser = findBySocket(head, client);
                   if (currentUser != NULL) {
                       strncpy(currentUser->username,
                               arguments[1],
                               sizeof(currentUser->username) - 1);
                       currentUser->username[sizeof(currentUser->username) - 1] = '\0';
                   }
                   pthread_mutex_unlock(&rw_lock);

                   snprintf(buffer, sizeof(buffer),
                            "You are now known as %s\nchat>",
                            arguments[1]);
                   send(client, buffer, strlen(buffer), 0);
               }
            }
            else if (strcmp(arguments[0], "connect") == 0) {
               if (arguments[1] == NULL) {
                   snprintf(buffer, sizeof(buffer),
                            "Usage: connect <username>\nchat>");
               } else {
                   pthread_mutex_lock(&rw_lock);
                   currentUser = findBySocket(head, client);
                   struct node *target = findU(head, arguments[1]);
                   if (currentUser && target) {
                       strncpy(currentUser->dm_with, target->username,
                               sizeof(currentUser->dm_with) - 1);
                       currentUser->dm_with[sizeof(currentUser->dm_with)-1] = '\0';

                       strncpy(target->dm_with, currentUser->username,
                               sizeof(target->dm_with) - 1);
                       target->dm_with[sizeof(target->dm_with)-1] = '\0';

                       snprintf(buffer, sizeof(buffer),
                                "Direct connection established with %s\nchat>",
                                target->username);
                   } else {
                       snprintf(buffer, sizeof(buffer),
                                "User '%s' not found.\nchat>",
                                arguments[1]);
                   }
                   pthread_mutex_unlock(&rw_lock);
               }
               send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "disconnect") == 0) {
               pthread_mutex_lock(&rw_lock);
               currentUser = findBySocket(head, client);
               if (currentUser && currentUser->dm_with[0] != '\0') {
                   struct node *target = findU(head, currentUser->dm_with);
                   if (target) {
                       target->dm_with[0] = '\0';
                   }
                   currentUser->dm_with[0] = '\0';
                   snprintf(buffer, sizeof(buffer),
                            "Direct connection closed.\nchat>");
               } else {
                   snprintf(buffer, sizeof(buffer),
                            "No active direct connection.\nchat>");
               }
               pthread_mutex_unlock(&rw_lock);
               send(client, buffer, strlen(buffer), 0);
            }
            else if (strcmp(arguments[0], "exit") == 0 ||
                     strcmp(arguments[0], "logout") == 0) {
               // remove user & close socket
               pthread_mutex_lock(&rw_lock);
               head = removeBySocket(head, client);
               pthread_mutex_unlock(&rw_lock);

               close(client);
               break;
            }
            else {
                // Chat message routing: DM or room-based

                char sender[30] = "unknown";
                char sender_room[30] = "";
                char sender_dm[30] = "";

                start_read();
                currentUser = findBySocket(head, client);
                if (currentUser != NULL) {
                    strncpy(sender, currentUser->username,
                            sizeof(sender) - 1);
                    sender[sizeof(sender)-1] = '\0';

                    strncpy(sender_room, currentUser->room,
                            sizeof(sender_room) - 1);
                    sender_room[sizeof(sender_room)-1] = '\0';

                    strncpy(sender_dm, currentUser->dm_with,
                            sizeof(sender_dm) - 1);
                    sender_dm[sizeof(sender_dm)-1] = '\0';
                }
                end_read();

                // format message
                snprintf(tmpbuf, sizeof(tmpbuf),
                         "\n::%s> %s\nchat>", sender, sbuffer);
                strcpy(sbuffer, tmpbuf);

                start_read();
                currentUser = head;
                while(currentUser != NULL) {
                    if (currentUser->socket != client) {
                        if (sender_dm[0] != '\0') {
                            // DM case: send only to DM partner
                            if (strcmp(currentUser->username, sender_dm) == 0) {
                                send(currentUser->socket , sbuffer , strlen(sbuffer) , 0 );
                            }
                        } else {
                            // Room case: send only to same room
                            if (strcmp(currentUser->room, sender_room) == 0) {
                                send(currentUser->socket , sbuffer , strlen(sbuffer) , 0 );
                            }
                        }
                    }
                    currentUser = currentUser->next;
                }
                end_read();
            }
      } else {
          // client closed connection
          pthread_mutex_lock(&rw_lock);
          head = removeBySocket(head, client);
          pthread_mutex_unlock(&rw_lock);
          close(client);
          break;
      }
   }

   return NULL;
}
