// SafeQueue.hpp
//
// Потокобезопасная очередь FIFO для передачи данных между потоком ввода
// (main) и потоком записи в журнал (writer) в консольном приложении.
//
// Это часть приложения (не библиотеки logger), поэтому лежит в app/,
// а не в include/logger/.

#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>

template <typename T>
class SafeQueue {
public:
    // Добавляет элемент в конец очереди и будит один ожидающий поток.
    void push(T value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            items_.push_back(std::move(value));
        }
        condition_.notify_one();
    }

    // Просит очередь завершить ожидание: поток, "спящий" внутри pop(),
    // проснётся и получит std::nullopt, как только очередь опустеет.
    // Используется, чтобы корректно остановить writer-поток при выходе
    // из приложения (команды "exit"/"quit").
    void requestStop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopRequested_ = true;
        }
        condition_.notify_one();
    }

    // Забирает элемент из начала очереди, блокируясь, если очередь пуста.
    // Возвращает:
    //   - значение из очереди, если оно есть;
    //   - std::nullopt, если очередь пуста И была вызвана requestStop()
    //     (это сигнал вызывающему коду завершить цикл обработки).
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        condition_.wait(lock, [this] { return !items_.empty() || stopRequested_; });

        if (items_.empty()) {
            return std::nullopt;
        }

        T value = std::move(items_.front());
        items_.pop_front();
        return value;
    }

private:
    std::deque<T> items_;
    std::mutex mutex_;
    std::condition_variable condition_;
    bool stopRequested_ = false;
};
