# 3 модуль, задание 8

Из-за того, что работа выполнялась при помощи WSL и Docker проверка корректности работы программы была сделана при помощи tcpdump.

## Проверка сегментов при отправке сообщений в задаче 6 (текстовое приложение из терминалов ниже)

### Отправка сообщений в 6 задаче:

![6 задача](Udp6.png)

### Сравнение сегментов (идентичны в моей программе и tcpdump)

![Тестирование](Testing.png)

## Проверка сегментов при отправке DNS пакетов через UDP (текстовое приложение из терминалов ниже)

### Вызов утилиты отправляющей DNS пакеты по UDP:

![Dig](CheckDNS.png)

### Сравнение сегментов (идентичны в моей программе и tcpdump)

![Тестирование](MyProg.png)

![Тестирование](Tcpdump.png)

## 1 пункт:

### Моя программа:

Filter (1-Task6, 2-DNS): 1

Port: 51000

Interface: docker0

Num: 1

Time: 7.482836s

Mac address sender: 32:96:04:af:82:c8

Mac address reciever: ff:ff:ff:ff:ff:ff

IP sender: 172.17.0.1:51000

IP reciever:172.17.255.255:51000

Num: 2

Time: 13.610502s

Mac address sender: d2:a7:0f:f0:9c:f0

Mac address reciever: ff:ff:ff:ff:ff:ff

IP sender: 172.17.0.5:51000

IP reciever:172.17.255.255:51000

### Tcpdump:

00:21:38.116162 32:96:04:af:82:c8 > ff:ff:ff:ff:ff:ff, ethertype IPv4 (0x0800), length 53: 172.17.0.1.51000 > 172.17.255.255.51000: UDP, length 11

00:21:45.043647 d2:a7:0f:f0:9c:f0 > ff:ff:ff:ff:ff:ff, ethertype IPv4 (0x0800), length 55: 172.17.0.5.51000 > 172.17.255.255.51000: UDP, length 13

## 1 пункт:

### Моя программа:

Filter (1-Task6, 2-DNS): 2

Interface: eth0

Num: 1

Time: 6.650504s

Mac address sender: 00:15:5d:36:52:e3

Mac address reciever: 00:15:5d:5b:22:d7

IP sender: 172.30.216.50:40258

IP reciever:8.8.8.8:53

Num: 2

Time: 6.756557s

Mac address sender: 00:15:5d:5b:22:d7

Mac address reciever: 00:15:5d:36:52:e3

IP sender: 8.8.8.8:53

IP reciever:172.30.216.50:40258

### Tcpdump:

00:31:19.487502 00:15:5d:36:52:e3 > 00:15:5d:5b:22:d7, ethertype IPv4 (0x0800), length 93: (tos 0x0, ttl 64, id 22425, offset 0, flags [none], proto UDP (17), length 79)
    172.30.216.50.40258 > 8.8.8.8.8.53: 25949+ [1au] A? google.com. (51)
    
00:31:19.593557 00:15:5d:5b:22:d7 > 00:15:5d:36:52:e3, ethertype IPv4 (0x0800), length 177: (tos 0x0, ttl 109, id 39551, offset 0, flags [none], proto UDP (17), length 163)
    8.8.8.8.8.53 > 172.30.216.50.40258: 25949 6/0/1 google.com. A 142.251.14.101, google.com. A 142.251.14.100, google.com. A 142.251.14.113, google.com. A 142.251.14.138, google.com. A 142.251.14.102, google.com. A 142.251.14.139 (135)
