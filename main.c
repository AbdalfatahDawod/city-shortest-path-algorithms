/*
Name: Abdalfatah Marwan Dawoud
ID: 1231540
Section 1
Dr. Ala Hashesh
*/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include<unistd.h>

#define FILENAME "cities.txt"
#define OUT_FILENAME "shortest_path.txt"
#define MAXLINE 100
#define MAXLEN 40
#define MAX_CITIES 300
#define HASH_SIZE 601
#define INF 1000000000

typedef struct node *Node;
typedef Node List;

struct node {
    char data[MAXLEN];
    int weight;
    Node Next;
};
typedef struct edge Edge;
struct edge {
    int from;
    int to;
    int weight;
};

typedef struct heap *Heap;
struct heap {
    Edge* arr;
    int size;
    int capacity;
};
typedef struct {
    char name[MAXLEN];
    int index;
} HashEntry;

typedef struct hashTable *HashTable;
struct hashTable
{
    int TableSize;
    HashEntry *Cells;
};

struct Graph {
    int numOfCities;
    List cities[MAX_CITIES];
    char names[MAX_CITIES][MAXLEN];
    HashTable cityHash;
};

typedef struct Graph *GraphPtr;

void DeleteList(List L) {
    Node P, temp;
    P = L->Next;
    L->Next = NULL;
    while (P != NULL) {
        temp = P->Next;
        free(P);
        P = temp;
    }
}

List MakeEmpty(List L) {
    if (L != NULL)
        DeleteList(L);
    L = (Node)malloc(sizeof(struct node));
    if (L == NULL) {
        printf("Out of memory!\n");
        return NULL;
    }
    L->Next = NULL;
    return L;
}

Node Find(char x[], List L) {
    Node P = L->Next;
    while (P != NULL && strcmp(P->data, x) != 0) {
        P = P->Next;
    }
    return P;
}

void InsertWithWeight(char x[], int weight, List L) {
    Node temp = (Node)malloc(sizeof(struct node));
    strncpy(temp->data, x, MAXLEN-1);
    temp->data[MAXLEN-1] = '\0';
    temp->weight = weight;
    temp->Next = L->Next;
    L->Next = temp;
}
Heap createMinHeap(int capacity) {
    Heap h = (Heap)malloc(sizeof(struct heap));
    h->arr = (Edge*)malloc((capacity + 1) * sizeof(Edge));
    h->size = 0;
    h->capacity = capacity;
    return h;
}

void swapEdges(Edge* a, Edge* b) {
    Edge temp = *a;
    *a = *b;
    *b = temp;
}

void heapifyUp(Heap h, int index) {
    while (index > 1 && h->arr[index].weight < h->arr[index / 2].weight) {
        swapEdges(&h->arr[index], &h->arr[index / 2]);
        index /= 2;
    }
}

void heapifyDown(Heap h) {
    int index = 1;
    int smallest;

    while (index <= h->size) {
        smallest = index;
        int left = 2 * index;
        int right = 2 * index + 1;

        if (left <= h->size && h->arr[left].weight < h->arr[smallest].weight)
            smallest = left;
        if (right <= h->size && h->arr[right].weight < h->arr[smallest].weight)
            smallest = right;
        if (smallest == index)
            break;
        swapEdges(&h->arr[index], &h->arr[smallest]);
        index = smallest;
    }
}

void insertEdge(Heap h, Edge e) {
    if (h->size == h->capacity)
        return;
    h->size++;
    h->arr[h->size] = e;
    heapifyUp(h, h->size);
}

Edge extractMin(Heap h) {
    Edge min = h->arr[1];
    h->arr[1] = h->arr[h->size];
    h->size--;
    heapifyDown(h);
    return min;
}
int hash(char name[]) {
    int sum = 0;

    for (int i = 0; name[i] != '\0'; i++) {
        sum = (sum * 31 + name[i]) % HASH_SIZE;
    }

    return sum;
}
GraphPtr CreateGraph() {
    GraphPtr g = (GraphPtr)malloc(sizeof(struct Graph));
    g->numOfCities = 0;

    g->cityHash = (HashTable)malloc(sizeof(struct hashTable));
    g->cityHash->TableSize = HASH_SIZE;
    g->cityHash->Cells = (HashEntry*)malloc(sizeof(HashEntry) * HASH_SIZE);

    for (int i = 0; i < HASH_SIZE; i++) {
        g->cityHash->Cells[i].name[0] = '\0';
        g->cityHash->Cells[i].index = -1;
    }

    for (int i = 0; i < MAX_CITIES; i++) {
        g->cities[i] = MakeEmpty(NULL);
        g->names[i][0] = '\0';
    }
    return g;
}

int findCityIndex(GraphPtr g, char* name) {
    int h = hash(name);
    int start = h;
    do {
        if (g->cityHash->Cells[h].name[0] == '\0') return -1;
        if (strcmp(g->cityHash->Cells[h].name, name) == 0) {
            return g->cityHash->Cells[h].index;
        }
        h = (h + 1) % HASH_SIZE;
    } while (h != start);
    return -1;
}

void AddCity(GraphPtr g, char* name) {
    if (g->numOfCities >= MAX_CITIES) {
        printf("Max cities reached!\n");
        return;
    }
    if (findCityIndex(g, name) != -1) return;

    strncpy(g->names[g->numOfCities], name, MAXLEN-1);

    int h = hash(name);

    while (g->cityHash->Cells[h].name[0] != '\0') {
        h = (h + 1) % HASH_SIZE;
    }
    strncpy(g->cityHash->Cells[h].name, name, MAXLEN-1);
    g->cityHash->Cells[h].index = g->numOfCities;
    g->numOfCities++;
}

void AddRoad(GraphPtr g, char* from, char* to, int weight) {
    int fromIdx = findCityIndex(g, from);
    int toIdx = findCityIndex(g, to);
    if (fromIdx == -1 || toIdx == -1) return;

    if (Find(to, g->cities[fromIdx]) != NULL) return;

    InsertWithWeight(to, weight, g->cities[fromIdx]);
    InsertWithWeight(from, weight, g->cities[toIdx]);
}

void freeGraph(GraphPtr g) {
    for (int i = 0; i < g->numOfCities; i++) {
        DeleteList(g->cities[i]);
    }
    free(g->cityHash->Cells);
    free(g->cityHash);
    free(g);
}

void LoadCities(GraphPtr graph, int *edgeCount){
    FILE* file = fopen(FILENAME, "r");
    if (file == NULL) {
        printf("File not found: %s\n", FILENAME);
        return;
    }

    char source[MAXLEN], destination[MAXLEN];
    int weight;
    while (fscanf(file, " %[^#]#%[^#]#%d", source, destination, &weight) == 3) {

        AddCity(graph, source);
        AddCity(graph, destination);
        AddRoad(graph, source, destination, weight);
        (*edgeCount)++;
    }
    printf("Our map has been loaded successfully!\n");
    fclose(file);
}


void RunDijkstra(GraphPtr graph, int srcIdx, int parent[], int dist[], int edgeCount) {
    int n = graph->numOfCities;
    bool visited[MAX_CITIES] = {false};

    for(int i=0; i<n; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }

    dist[srcIdx] = 0;
    Heap h = createMinHeap(edgeCount * 2 + n);

    Edge startEdge = {-1, srcIdx, 0};
    insertEdge(h, startEdge);

    while (h->size > 0) {
        Edge minEdge = extractMin(h);
        int u = minEdge.to;

        if (visited[u]) continue;
        visited[u] = true;

        Node temp = graph->cities[u]->Next;
        while (temp != NULL) {
            int v = findCityIndex(graph, temp->data);
            int weight = temp->weight;

            if (!visited[v] && dist[u] != INF &&
                dist[u] + weight < dist[v]) {

                dist[v] = dist[u] + weight;
                parent[v] = u;

                Edge newEdge = {u, v, dist[v]};
                insertEdge(h, newEdge);
            }
            temp = temp->Next;
        }
    }

    free(h->arr);
    free(h);
}

void RunBFS(GraphPtr graph, int srcIdx, int parent[], int dist[]) {
    int n = graph->numOfCities;
    bool visited[MAX_CITIES] = {false};
    int queue[MAX_CITIES];
    int front = 0, rear = 0;

    for(int i=0; i<n; i++) {
        dist[i] = -1;
        parent[i] = -1;
    }

    visited[srcIdx] = true;
    dist[srcIdx] = 0;
    queue[rear++] = srcIdx;

    while(front < rear) {
        int u = queue[front++];

        Node temp = graph->cities[u]->Next;
        while(temp != NULL) {
            int v = findCityIndex(graph, temp->data);

            if(!visited[v]) {
                visited[v] = true;
                dist[v] = dist[u] + 1;
                parent[v] = u;
                queue[rear++] = v;
            }
            temp = temp->Next;
        }
    }
}

void PrintPath(GraphPtr g, int parent[], int destIdx, int sourceIndex, FILE* out, int* totalWeight) {
    if (parent[destIdx] == -1 && destIdx != sourceIndex) {
        if(out) fprintf(out, "No path found.\n");
        else printf("No path found.\n");
        return;
    }
    int path[MAX_CITIES];
    int count = 0;
    int curr = destIdx;

    while(curr != -1) {
        path[count++] = curr;
        curr = parent[curr];
    }

    if(path[count-1] != sourceIndex) {
        if(out) fprintf(out, "No path found.\n");
        else printf("No path found.\n");
        return;
    }

    if(out) fprintf(out, "Path: ");
    else printf("Path: ");

    *totalWeight = 0;

    for(int i = count-1; i >= 0; i--) {
        int u = path[i];
        if(out) fprintf(out, "%s", g->names[u]);
        else printf("%s", g->names[u]);

        if(i > 0) {
            int v = path[i-1];
            int w = 0;
            Node p = g->cities[u]->Next;
            while(p) {
                if(strcmp(p->data, g->names[v])==0) {
                    w = p->weight;
                    break;
                }
                p = p->Next;
            }
            *totalWeight += w;

            if(out) fprintf(out, " -> (%d) -> ", w);
            else printf(" -> (%d) -> ", w);
        }
    }
    if(out) fprintf(out, "\n");
    else printf("\n");
}

void PrintComparison(GraphPtr g, FILE* out, int destIdx, int sourceIndex,
                     int parentD[], int distD[], double timeD,
                     int parentB[], int distB[], double timeB) {
    int weightD = 0;
    int weightB = 0;

    if (distD[destIdx] == INF) {
        if(out) fprintf(out, "Destination unreachable.\n");
        else printf("Destination unreachable.\n");
        return;
    }

    if(out) fprintf(out, "Shortest path using Dijkstra Algorithm:\n");
    else printf("\nShortest path using Dijkstra Algorithm:\n");

    PrintPath(g, parentD, destIdx, sourceIndex, out, &weightD);

    if(out) fprintf(out, "Total Distance: %d km\n", distD[destIdx]);
    else printf("Total Distance: %d km\n", distD[destIdx]);

    if(out) fprintf(out, "Time: %f ms\n\n", timeD);
    else printf("Time: %f ms\n", timeD);

    if(out) fprintf(out, "Shortest path using BFS Algorithm:\n");
    else printf("\nShortest path using BFS Algorithm:\n");

    PrintPath(g, parentB, destIdx, sourceIndex, out, &weightB);

    if(out) fprintf(out, "Total Distance: %d km\n", weightB);
    else printf("Total Distance: %d km\n", weightB);

    if(out) fprintf(out, "Time: %f ms\n", timeB);
    else printf("Time: %f ms\n", timeB);
}

void displayMenu(){
    printf("------------------------------------------------------------------------------------------");
    printf("\nWhat would you like to do next? Choose an option from the menu:\n");
    printf("1. Load cities\n");
    printf("2. Enter source city\n");
    printf("3. Enter destination city\n");
    printf("4. Exit\n");
    printf("Enter your choice: ");
}

int main() {
    int edgeCount = 0;
    int parentDijkstra[MAX_CITIES];
    int distDijkstra[MAX_CITIES];
    int parentBFS[MAX_CITIES];
    int distBFS[MAX_CITIES];
    int sourceIndex = -1;
    int destIndex = -1;
    int computed = 0;
    double dijkstraTime = 0.0;
    double bfsTime = 0.0;
    struct timespec start,end;
    GraphPtr graph = CreateGraph();
    int choice;
    char city[MAXLEN];

     printf("City Map Shortest Path System\n");

    do {
        displayMenu();
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            printf("Invalid input. Please enter a number.\n");
            continue;
        }
        while (getchar() != '\n');

        switch (choice) {
            case 1:
                LoadCities(graph, &edgeCount);
                printf("Number of cities: %d\tNumber of roads: %d\n\n", graph->numOfCities, edgeCount);
                break;

            case 2:
                printf("\nEnter source city: ");
                fgets(city, MAXLEN, stdin);

                char *pos;
                if ((pos=strchr(city, '\n')) != NULL)
                    *pos = '\0';
                if ((pos=strchr(city, '\r')) != NULL)
                 *pos = '\0';
                sourceIndex = findCityIndex(graph, city);
                if (sourceIndex == -1) {
                    printf("City not found.\n\n");
                    computed = 0;
                    break;
                }

                clock_gettime(CLOCK_MONOTONIC,&start);
                RunDijkstra(graph, sourceIndex, parentDijkstra, distDijkstra, edgeCount);
                clock_gettime(CLOCK_MONOTONIC,&end);
                dijkstraTime = (double)(end.tv_sec - start.tv_sec) +(end.tv_nsec-start.tv_nsec)/ 1e6;

                  clock_gettime(CLOCK_MONOTONIC,&start);
                RunBFS(graph, sourceIndex, parentBFS, distBFS);
                  clock_gettime(CLOCK_MONOTONIC,&end);
                bfsTime = (double)(end.tv_sec - start.tv_sec) +(end.tv_nsec-start.tv_nsec)/ 1e6;

                computed = 1;
                printf("Algorithms executed from source: %s\n", city);
                break;

            case 3:
                if(!computed) {
                    printf("Please enter a source city first (Option 2).\n\n");
                    break;
                }
                printf("\nEnter destination city: ");
                fgets(city, MAXLEN, stdin);
                if ((pos=strchr(city, '\n')) != NULL)
                    *pos = '\0';
                if ((pos=strchr(city, '\r')) != NULL)
                *pos = '\0';

                destIndex = findCityIndex(graph, city);
                if (destIndex == -1) {
                    printf("City not found.\n\n");
                    break;
                }

                PrintComparison(graph, NULL, destIndex, sourceIndex,
                                parentDijkstra, distDijkstra, dijkstraTime,
                                parentBFS, distBFS, bfsTime);
                break;

            case 4:
                if (computed && destIndex != -1) {
                    FILE* out = fopen(OUT_FILENAME, "w");
                    if(out) {
                        fprintf(out, "Source: %s\nDestination: %s\n\n", graph->names[sourceIndex], graph->names[destIndex]);
                        PrintComparison(graph, out, destIndex, sourceIndex,
                                        parentDijkstra, distDijkstra, dijkstraTime,
                                        parentBFS, distBFS, bfsTime);
                        fclose(out);
                        printf("\nResults saved to %s\n", OUT_FILENAME);
                    } else {
                        printf("Error creating output file.\n");
                    }
                } else {
                      FILE* out = fopen(OUT_FILENAME, "w");
                       if(out) {
                        fprintf(out, "No path calculated before exit.\n");
                        fclose(out);
                       }
                }
                printf("\nExiting...\n\n");
                break;

            default:
                printf("Invalid choice. Try again.\n");
        }
    } while (choice != 4);

    freeGraph(graph);
    return 0;
}
