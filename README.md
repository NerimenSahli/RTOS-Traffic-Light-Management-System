# RTOS-Traffic-Light-Management-System
Real-time traffic intersection controller running FreeRTOS on an STM32F411, written in C++. Pedestrian crossings and an approaching train receive the highest priority: they preempt the normal vehicle cycle through task priorities, semaphores and message queues, while the lights return safely to their regular sequence afterwards.
