// list.h

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

struct node {
   char username[30];
   int socket;
   char room[30];      // current room name
   char dm_with[30];   // direct-message partner username ("" if none)
   struct node *next;
};

/**************** USER LIST ****************/

// insert node at the first location (only if username not already present)
struct node* insertFirstU(struct node *head, int socket, char *username, const char *room);

// find a node with given username
struct node* findU(struct node *head, char* username);

// find a node with given socket descriptor
struct node* findBySocket(struct node *head, int socket);

// remove node with given socket; returns (possibly new) head
struct node* removeBySocket(struct node *head, int socket);

// free entire user list
void freeUserList(struct node *head);
