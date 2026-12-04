#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CAP 101

#define READY 1
#define WAITING 2
#define TERMINATED 3

struct PCB{
    int pid;
    char name[50];

    int cpu_burst;
    int io_start;
    int io_duration;

    int cpu_done;
    int io_remaining;
    int io_done;

    int completion_time;
    int turnaround;
    int waiting;

    int killed;
    int state;

    struct PCB* next;
    struct PCB* hnext;
};

struct Queue{
    struct PCB* front;
    struct PCB* rear;
};

struct Kill{
    int pid;
    int time;
    int applied;
};

// HashMap
struct PCB* hash[CAP];

// Queues
struct Queue ready={NULL,NULL};
struct Queue wait={NULL,NULL};
struct Queue terminated={NULL,NULL};


// Hash function
int hashFunction(int pid){
    int index=pid%CAP;

    if(index<0){
        index+=CAP;
    }

    return index;
}


// Insert process into HashMap
void insertHash(struct PCB* p){
    int index=hashFunction(p->pid);

    p->hnext=hash[index];
    hash[index]=p;
}


// Search process using PID
struct PCB* searchHash(int pid){
    int index=hashFunction(pid);

    struct PCB* temp=hash[index];

    while(temp!=NULL){
        if(temp->pid==pid){
            return temp;
        }

        temp=temp->hnext;
    }

    return NULL;
}


// Insert into Queue
void enqueue(struct Queue* q,struct PCB* p){

    p->next=NULL;

    if(q->rear==NULL){
        q->front=p;
        q->rear=p;
    }
    else{
        q->rear->next=p;
        q->rear=p;
    }
}


// Remove from Queue
struct PCB* dequeue(struct Queue* q){

    if(q->front==NULL){
        return NULL;
    }

    struct PCB* temp=q->front;

    q->front=q->front->next;

    if(q->front==NULL){
        q->rear=NULL;
    }

    temp->next=NULL;

    return temp;
}


// Remove a particular process from Queue
void removeQueue(struct Queue* q,struct PCB* p){

    struct PCB* temp=q->front;
    struct PCB* prev=NULL;

    while(temp!=NULL){

        if(temp==p){

            if(prev==NULL){
                q->front=temp->next;
            }
            else{
                prev->next=temp->next;
            }

            if(q->rear==temp){
                q->rear=prev;
            }

            temp->next=NULL;

            return;
        }

        prev=temp;
        temp=temp->next;
    }
}


// Update all I/O operations
void updateIO(int time){

    struct PCB* temp=wait.front;
    struct PCB* prev=NULL;

    while(temp!=NULL){

        struct PCB* next=temp->next;

        temp->io_remaining--;

        if(temp->io_remaining==0){

            if(prev==NULL){
                wait.front=next;
            }
            else{
                prev->next=next;
            }

            if(wait.rear==temp){
                wait.rear=prev;
            }

            temp->next=NULL;
            temp->state=READY;

            enqueue(&ready,temp);

            printf("Time %d: PID %d completed I/O\n",
                   time,temp->pid);
        }
        else{
            prev=temp;
        }

        temp=next;
    }
}


// Terminate a process
void terminateProcess(struct PCB* p,int time){

    p->state=TERMINATED;
    p->completion_time=time;

    enqueue(&terminated,p);
}


// Apply Kill Events
void applyKills(struct Kill kills[],int k,
                struct PCB** running,
                int* terminatedCount,
                int time){

    for(int i=0;i<k;i++){

        if(kills[i].time==time && kills[i].applied==0){

            kills[i].applied=1;

            struct PCB* p=searchHash(kills[i].pid);

            if(p!=NULL && p->state!=TERMINATED){

                if(p==*running){
                    *running=NULL;
                }
                else if(p->state==READY){
                    removeQueue(&ready,p);
                }
                else if(p->state==WAITING){
                    removeQueue(&wait,p);
                }

                p->killed=1;

                terminateProcess(p,time);

                (*terminatedCount)++;

                printf("Time %d: PID %d killed\n",
                       time,p->pid);
            }
        }
    }
}


// Main Scheduler
void scheduler(struct PCB* processes[],
               int n,
               struct Kill kills[],
               int k){

    int time=0;
    int terminatedCount=0;

    struct PCB* running=NULL;

    while(terminatedCount<n){

        // 1.apply kill events at start of tick
        applyKills(kills,k,&running,
                   &terminatedCount,time);


        // 2.update all waiting I/O processes
        updateIO(time);


        // 3.select next process using FCFS
        if(running==NULL){
            running=dequeue(&ready);
        }


        // 4.Execute process
        if(running!=NULL){

            printf("Time %d: PID %d (%s) running\n",
                   time,running->pid,running->name);

            running->cpu_done++;


            // Check if CPU burst is completed
            if(running->cpu_done==running->cpu_burst){

                printf("Time %d: PID %d completed\n",
                       time+1,running->pid);

                terminateProcess(running,time+1);

                terminatedCount++;

                running=NULL;
            }


            // Check for I/O request
            else if(running->io_start>0 &&
                    running->cpu_done==running->io_start &&
                    running->io_duration>0 &&
                    running->io_done==0){

                running->io_done=1;

                running->io_remaining=running->io_duration;

                running->state=WAITING;

                enqueue(&wait,running);

                printf("Time %d: PID %d requested I/O\n",
                       time+1,running->pid);

                running=NULL;
            }

        }
        else{
            printf("Time %d: CPU Idle\n",time);
        }


        // One CPU time unit passes
        sleep(1);

        time++;
    }
}


// Display Final Results
void display(struct PCB* processes[],int n){

    printf("\n\n========== FINAL PROCESS DETAILS ==========\n\n");

    printf("%-10s %-15s %-8s %-8s %-12s %-10s %-12s\n",
           "PID","Name","CPU","IO","Status",
           "Turnaround","Waiting");

    for(int i=0;i<n;i++){

        struct PCB* p=processes[i];

        if(p->killed){

            printf("%-10d %-15s %-8d %-8d %-12s %-10s %-12s\n",
                   p->pid,p->name,p->cpu_burst,
                   p->io_duration,"KILLED","-","-");
        }
        else{

            p->turnaround=p->completion_time;

            p->waiting=p->turnaround-p->cpu_burst;

            printf("%-10d %-15s %-8d %-8d %-12s %-10d %-12d\n",
                   p->pid,p->name,p->cpu_burst,
                   p->io_duration,"OK",
                   p->turnaround,p->waiting);
        }
    }
}


int main(){

    int n,k;

    printf("Enter number of processes: ");
    scanf("%d",&n);

    struct PCB** processes=
        (struct PCB**)malloc(n*sizeof(struct PCB*));

    if(processes==NULL){
        printf("Memory allocation failed\n");
        return 1;
    }


    // Process Initialization
    printf("\nEnter process details:\n");
    printf("Name PID CPU_Burst IO_Start IO_Duration\n\n");

    for(int i=0;i<n;i++){

        struct PCB* p=
            (struct PCB*)malloc(sizeof(struct PCB));

        if(p==NULL){
            printf("Memory allocation failed\n");
            return 1;
        }

        char ioStart[20];
        char ioDuration[20];

        scanf("%s%d%d%s%s",
              p->name,&p->pid,&p->cpu_burst,
              ioStart,ioDuration);

        if(strcmp(ioStart,"-")==0){
            p->io_start=-1;
            p->io_duration=0;
        }
        else{
            p->io_start=atoi(ioStart);
            p->io_duration=atoi(ioDuration);
        }

        p->cpu_done=0;
        p->io_remaining=0;
        p->io_done=0;

        p->completion_time=0;
        p->turnaround=0;
        p->waiting=0;

        p->killed=0;
        p->state=READY;

        p->next=NULL;
        p->hnext=NULL;

        processes[i]=p;

        // Insert into HashMap
        insertHash(p);

        // Initially all processes enter Ready Queue
        enqueue(&ready,p);
    }


    // Kill Event Initialization
    printf("\nEnter number of kill events: ");
    scanf("%d",&k);

    struct Kill* kills=
        (struct Kill*)malloc(k*sizeof(struct Kill));

    if(k>0 && kills==NULL){
        printf("Memory allocation failed\n");
        return 1;
    }

    if(k>0){
        printf("\nEnter kill events (KILL PID TIME):\n");

        for(int i=0;i<k;i++){

            char command[20];

            scanf("%s%d%d",
                  command,&kills[i].pid,&kills[i].time);

            kills[i].applied=0;
        }
    }


    // Run FCFS Scheduler
    printf("\n========== EXECUTION STARTED ==========\n\n");

    scheduler(processes,n,kills,k);


    // Display Results
    display(processes,n);


    // Empty Terminated Queue
    while(dequeue(&terminated)!=NULL){
        // Removing terminated processes
    }


    // Free allocated memory
    for(int i=0;i<n;i++){
        free(processes[i]);
    }

    free(processes);
    free(kills);

    return 0;
}
