
#include "bus.h"

int bus_add_stop_node(BusStop **head, BusStop stop)
{
    BusStop *current = *head;
    BusStop *previous = NULL;

    if (stop.position <= 0)
        return BUS_INVALID;

    while (current != NULL &&
           current->position < stop.position)
    {
        previous = current;
        current = current->next;
    }

    if (current != NULL &&
        current->position == stop.position)
    {
        return BUS_CONFLICT;
    }

    BusStop *node = malloc(sizeof(BusStop));

    if (node == NULL)
        return BUS_DB_ERROR;

    *node = stop;

    node->prev = previous;
    node->next = current;

    if (previous != NULL)
        previous->next = node;
    else
        *head = node;

    if (current != NULL)
        current->prev = node;

    return BUS_SUCCESS;
}

void bus_display_stops(BusStop *head)
{
    printf("\nForward Route:\n");

    while (head != NULL)
    {
        printf("%d. %s - %s\n",
               head->position,
               head->name,
               head->dep_time);

        head = head->next;
    }
}

void bus_display_reverse(BusStop *head)
{
    if (head == NULL)
        return;

    while (head->next != NULL)
        head = head->next;

    printf("\nReturn Route:\n");

    while (head != NULL)
    {
        printf("%d. %s\n",
               head->position,
               head->name);

        head = head->prev;
    }
}

void bus_free_stops(BusStop **head)
{
    while (*head != NULL)
    {
        BusStop *temp = *head;

        *head = (*head)->next;

        free(temp);
    }
}

void bus_queue_init(BusQueue *queue)
{
    queue->front = NULL;
    queue->rear = NULL;
}

int bus_enqueue(BusQueue *queue,
                int pass_id, int student_id)
{
    BusWaitNode *node =
        malloc(sizeof(BusWaitNode));

    if (node == NULL)
        return BUS_DB_ERROR;

    node->pass_id = pass_id;
    node->student_id = student_id;
    node->next = NULL;

    if (queue->rear == NULL)
    {
        queue->front = node;
        queue->rear = node;
    }
    else
    {
        queue->rear->next = node;
        queue->rear = node;
    }

    return BUS_SUCCESS;
}

int bus_dequeue(BusQueue *queue)
{
    if (queue->front == NULL)
        return -1;

    BusWaitNode *temp = queue->front;

    int pass_id = temp->pass_id;

    queue->front = temp->next;

    if (queue->front == NULL)
        queue->rear = NULL;

    free(temp);

    return pass_id;
}

void bus_free_queue(BusQueue *queue)
{
    while (queue->front != NULL)
    {
        bus_dequeue(queue);
    }
}
