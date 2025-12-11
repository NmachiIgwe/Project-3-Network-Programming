#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include "list.h"

// insert node at the first location
struct node* insertFirstU(struct node *head, int socket, char *username, const char *room) {

   if(findU(head, username) == NULL) {
       // create a node
       struct node *link = (struct node*) malloc(sizeof(struct node));
       if (!link) {
           perror("malloc");
           return head;
       }

       link->socket = socket;
       strncpy(link->username, username, sizeof(link->username) - 1);
       link->username[sizeof(link->username) - 1] = '\0';

       if (room) {
           strncpy(link->room, room, sizeof(link->room) - 1);
           link->room[sizeof(link->room) - 1] = '\0';
       } else {
           link->room[0] = '\0';
       }

       link->dm_with[0] = '\0';  // no DM by default

       // point it to old first node
       link->next = head;

       // new head
       head = link;
   }
   else {
       printf("Duplicate: %s\n", username);
   }
   return head;
}

// find a node with given username
struct node* findU(struct node *head, char* username) {

   struct node* current = head;

   if(head == NULL) {
      return NULL;
   }

   while(current != NULL && strcmp(current->username, username) != 0) {
      current = current->next;
   }
   return current;
}

// find a node by socket descriptor
struct node* findBySocket(struct node *head, int socket) {
    struct node *current = head;
    while (current != NULL) {
        if (current->socket == socket) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

// remove node by socket descriptor, return new head
struct node* removeBySocket(struct node *head, int socket) {
    struct node *current = head;
    struct node *prev = NULL;

    while (current != NULL) {
        if (current->socket == socket) {
            if (prev == NULL) {
                head = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            break;
        }
        prev = current;
        current = current->next;
    }
    return head;
}

// free entire user list
void freeUserList(struct node *head) {
    struct node *current = head;
    while (current != NULL) {
        struct node *tmp = current;
        current = current->next;
        free(tmp);
    }
}
