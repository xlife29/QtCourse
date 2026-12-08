#include <QMutex>
#include <QQueue>
#include <QSemaphore>
#include <QThread>
#include <QDebug>

namespace {
const int BufferCapacity = 5;
const int ItemCount = 10;
QSemaphore freeSlots(BufferCapacity);
QSemaphore usedSlots(0);
QMutex queueMutex;
QQueue<int> queue;
int consumedCount = 0;
int consumedTotal = 0;
}

class ProducerThread : public QThread
{
protected:
    void run() override
    {
        for (int value = 1; value <= ItemCount; ++value) {
            freeSlots.acquire();
            queueMutex.lock();
            queue.enqueue(value);
            queueMutex.unlock();
            qInfo() << "producer ->" << value;
            usedSlots.release();
            msleep(15);
        }

        freeSlots.acquire();
        queueMutex.lock();
        queue.enqueue(-1); // sentinel: consumer finishes after draining the queue
        queueMutex.unlock();
        usedSlots.release();
    }
};

class ConsumerThread : public QThread
{
protected:
    void run() override
    {
        while (true) {
            usedSlots.acquire();
            queueMutex.lock();
            const int value = queue.dequeue();
            queueMutex.unlock();
            freeSlots.release();

            if (value == -1)
                break;
            ++consumedCount;
            consumedTotal += value;
            qInfo() << "consumer <-" << value;
            msleep(30);
        }
    }
};

int main()
{
    ProducerThread producer;
    ConsumerThread consumer;
    consumer.start();
    producer.start();
    producer.wait();
    consumer.wait();
    qInfo() << "semaphore demo finished";
    return consumedCount == ItemCount
            && consumedTotal == ItemCount * (ItemCount + 1) / 2 ? 0 : 1;
}
