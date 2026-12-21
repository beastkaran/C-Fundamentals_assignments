#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct Buffer{
    int *buf;
    int cap;
    int front;
    int rear;
    int count;
    int done;
    pthread_mutex_t lock;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
}Buffer;

typedef struct ProducerArgs{
    int id;
    int start;
    int end;
}ProducerArgs;

Buffer b;
int *inputs=NULL;

long long total_sum=0;
long long total_consumed=0;

pthread_mutex_t stats_lock;

int initializeBuffer(int capacity){
    b.buf=(int*)malloc(sizeof(int)*capacity);

    if(b.buf==NULL){
        printf("Memory allocation failed\n");
        return 0;
    }

    b.cap=capacity;
    b.front=0;
    b.rear=0;
    b.count=0;
    b.done=0;

    pthread_mutex_init(&b.lock,NULL);
    pthread_cond_init(&b.not_full,NULL);
    pthread_cond_init(&b.not_empty,NULL);
    pthread_mutex_init(&stats_lock,NULL);

    return 1;
}

void insert_val(int value){
    pthread_mutex_lock(&b.lock);

    while(b.count==b.cap){
        pthread_cond_wait(&b.not_full,&b.lock);
    }

    b.buf[b.rear]=value;
    b.rear=(b.rear+1)%b.cap;
    b.count++;

    pthread_cond_signal(&b.not_empty);

    pthread_mutex_unlock(&b.lock);
}

int remove_val(int *ok){
    pthread_mutex_lock(&b.lock);

    while(b.count==0 && !b.done){
        pthread_cond_wait(&b.not_empty,&b.lock);
    }

    if(b.count==0 && b.done){
        pthread_mutex_unlock(&b.lock);
        *ok=0;
        return 0;
    }

    int val=b.buf[b.front];
    b.front=(b.front+1)%b.cap;
    b.count--;

    *ok=1;

    pthread_cond_signal(&b.not_full);

    pthread_mutex_unlock(&b.lock);

    return val;
}

void* produce(void* arg){
    ProducerArgs* p=(ProducerArgs*)arg;

    for(int i=p->start;i<p->end;i++){
        insert_val(inputs[i]);
    }

    return NULL;
}

void* consume(void* arg){
    (void)arg;

    long long local_sum=0;
    long long local_count=0;

    while(1){
        int ok=0;
        int val=remove_val(&ok);

        if(!ok){
            break;
        }

        local_sum+=val;
        local_count++;
    }

    pthread_mutex_lock(&stats_lock);

    total_sum+=local_sum;
    total_consumed+=local_count;

    pthread_mutex_unlock(&stats_lock);

    return NULL;
}

void destroyBuffer(){
    pthread_mutex_destroy(&b.lock);
    pthread_cond_destroy(&b.not_full);
    pthread_cond_destroy(&b.not_empty);
    pthread_mutex_destroy(&stats_lock);

    free(b.buf);
    b.buf=NULL;
}

int main(){
    int n,p,c,s;

    if(scanf("%d %d %d %d",&n,&p,&c,&s)!=4){
        printf("Error: Invalid input.\n");
        return 1;
    }

    if(n<1 || n>100000 || p<1 || p>10 || c<1 || c>10 || s<1 || s>1000){
        printf("Error: Invalid input.\n");
        return 1;
    }

    inputs=(int*)malloc(sizeof(int)*n);

    if(inputs==NULL){
        printf("Memory allocation failed\n");
        return 1;
    }

    for(int i=0;i<n;i++){
        if(scanf("%d",&inputs[i])!=1 || inputs[i]<=0){
            printf("Error: Invalid input.\n");
            free(inputs);
            return 1;
        }
    }

    if(!initializeBuffer(s)){
        free(inputs);
        return 1;
    }

    pthread_t* prod_threads=(pthread_t*)malloc(sizeof(pthread_t)*p);
    pthread_t* cons_threads=(pthread_t*)malloc(sizeof(pthread_t)*c);

    ProducerArgs* args=(ProducerArgs*)malloc(sizeof(ProducerArgs)*p);

    if(prod_threads==NULL || cons_threads==NULL || args==NULL){
        printf("Memory allocation failed\n");

        free(prod_threads);
        free(cons_threads);
        free(args);
        free(inputs);

        destroyBuffer();
        return 1;
    }

    int base=n/p;
    int rem=n%p;
    int curr=0;

    for(int i=0;i<p;i++){
        int take=base+(i<rem ? 1:0);

        args[i].id=i;
        args[i].start=curr;
        args[i].end=curr+take;

        curr+=take;

        pthread_create(&prod_threads[i],NULL,produce,&args[i]);
    }

    for(int i=0;i<c;i++){
        pthread_create(&cons_threads[i],NULL,consume,NULL);
    }

    for(int i=0;i<p;i++){
        pthread_join(prod_threads[i],NULL);
    }

    pthread_mutex_lock(&b.lock);

    b.done=1;

    pthread_cond_broadcast(&b.not_empty);

    pthread_mutex_unlock(&b.lock);

    for(int i=0;i<c;i++){
        pthread_join(cons_threads[i],NULL);
    }

    printf("Total elements consumed: %lld\n",total_consumed);
    printf("Sum of elements: %lld\n",total_sum);

    free(prod_threads);
    free(cons_threads);
    free(args);
    free(inputs);

    destroyBuffer();

    return 0;
}
