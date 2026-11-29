
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HASH_SIZE 2003
#define DATA_SIZE 100

struct Node{
    int key;
    char data[DATA_SIZE];

    struct Node* prev;
    struct Node* next;

    struct Node* hashNext;
};

struct Node* front=NULL;
struct Node* rear=NULL;

struct Node* hashMap[HASH_SIZE];

int capacity=0;
int count=0;

// Calculate hash index
int hashFunction(int key){
    int index=key%HASH_SIZE;

    if(index<0){
        index=index+HASH_SIZE;
    }

    return index;
}

// Search key in HashMap
struct Node* searchHash(int key){
    int index=hashFunction(key);

    struct Node* temp=hashMap[index];

    while(temp!=NULL){
        if(temp->key==key){
            return temp;
        }

        temp=temp->hashNext;
    }

    return NULL;
}

// Insert node into HashMap
void insertHash(struct Node* n){
    int index=hashFunction(n->key);

    n->hashNext=hashMap[index];
    hashMap[index]=n;

    return;
}

// Delete node from HashMap
void deleteHash(int key){
    int index=hashFunction(key);

    struct Node* temp=hashMap[index];
    struct Node* prevNode=NULL;

    while(temp!=NULL){
        if(temp->key==key){

            if(prevNode==NULL){
                hashMap[index]=temp->hashNext;
            }
            else{
                prevNode->hashNext=temp->hashNext;
            }

            return;
        }

        prevNode=temp;
        temp=temp->hashNext;
    }

    return;
}

// Add node at front (MRU)
void addFront(struct Node* n){
    n->prev=NULL;
    n->next=front;

    if(front==NULL){
        rear=n;
    }
    else{
        front->prev=n;
    }

    front=n;

    return;
}

// Remove node from DLL
void removeNode(struct Node* n){

    if(n->prev!=NULL){
        n->prev->next=n->next;
    }
    else{
        front=n->next;
    }

    if(n->next!=NULL){
        n->next->prev=n->prev;
    }
    else{
        rear=n->prev;
    }

    return;
}

// Move accessed node to front
void moveToFront(struct Node* n){

    if(front==n){
        return;
    }

    removeNode(n);
    addFront(n);

    return;
}

// Initialize cache
void createCache(int size){
    capacity=size;
    count=0;

    front=NULL;
    rear=NULL;

    for(int i=0;i<HASH_SIZE;i++){
        hashMap[i]=NULL;
    }

    return;
}

// Get value using key
char* get(int key){

    struct Node* n=searchHash(key);
    if(n==NULL){
        return NULL;
    }

    moveToFront(n);

    return n->data;
}

// Remove least recently used node
void evict(){

    if(rear==NULL){
        return;
    }

    struct Node* temp=rear;

    deleteHash(temp->key);
    removeNode(temp);

    free(temp);
    count--;

    return;
}

// Insert or update key-value pair
void put(int key,char data[]){

    if(capacity<=0){
        return;
    }

    struct Node* n=searchHash(key);

    // If key already exists, update it
    if(n!=NULL){

        strcpy(n->data,data);
        moveToFront(n);

        return;
    }

    // Remove LRU node if cache is full
    if(count==capacity){
        evict();
    }

    struct Node* newNode=(struct Node*)malloc(sizeof(struct Node));

    if(newNode==NULL){
        printf("Memory allocation failed\n");
        return;
    }

    newNode->key=key;
    strcpy(newNode->data,data);

    newNode->prev=NULL;
    newNode->next=NULL;
    newNode->hashNext=NULL;

    addFront(newNode);
    insertHash(newNode);

    count++;

    return;
}

// Free all allocated memory
void freeCache(){
    struct Node* curr=front;
    struct Node* nextNode;

    while(curr!=NULL){
        nextNode=curr->next;
        free(curr);
        curr=nextNode;
    }

    front=NULL;
    rear=NULL;
    count=0;

    for(int i=0;i<HASH_SIZE;i++){
        hashMap[i]=NULL;
    }

    return;
}

int main(){

    int size,key;
    char command[20];
    char data[DATA_SIZE];

    while(1){

        if(scanf("%19s",command)!=1){
            break;
        }

        if(strcmp(command,"createCache")==0){
            scanf("%d",&size);

            if(size<1 || size>1000){
                printf("Invalid capacity\n");
                continue;
            }
            createCache(size);
        }

        else if(strcmp(command,"put")==0){
            scanf("%d %99s",&key,data);
            put(key,data);
        }

        else if(strcmp(command,"get")==0){
            scanf("%d",&key);
            char* result=get(key);

            if(result==NULL){
                printf("NULL\n");
            }
            else{
                printf("%s\n",result);
            }
        }

        else if(strcmp(command,"exit")==0){
            freeCache();
            return 0;
        }
    }

    freeCache();

    return 0;
}
