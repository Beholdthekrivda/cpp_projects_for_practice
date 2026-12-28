## Как пользоваться

```
1. Подготовка
wget https://fast.dpdk.org/rel/dpdk-26.11.tar.xz // скачиваем нужную версию dpdk
tar xJf dpdk-26.11.tar.xz // разархивируем
cp basicfwd.c dpdk-26.11/examples/skeleton/ // копируем с заменой
cp meson.build dpdk-26.11/examples/skeleton/ // копируем файл сборки
meson setup build -Dexamples=skeleton
ninja -C build
sudo ./usertools/dpdk-hugepages.py --setup 1G // создаем hugepages (значение можно поменять)
2. Запуск
Понадобится три терминала
Треминал 1:
sudo ./build/examples/dpdk-skeleton -l 0 --no-pci \
  --vdev=net_tap0,iface=tap_in \
  --vdev=virtio_user0,path=/dev/vhost-net,iface=tap0 -- --ipsrc 10.0.0.5 --ipdst 10.0.0.2 --portdst 9000 --proto UDP // рабочий пример запуска программы (обязательно выбираем UDP, тк другого не реализовано)
// флаги конфигурации правила: --ipsrc --ipdst --masksrc --maskdst --portsrc --portdst --proto 
Терминал 2:
sudo ip link set tap0 up // поднимаем интерфейс, тк по умолчанию при создании он в состоянии DOWN
sudo tcpdump -ni tap0 udp 
Терминал 3:
sudo python3 -c "from scapy.all import *; sendp(Ether(dst='mac адрес port 0 (смотреть в выводе запуска dpdk)')/IP(src='10.0.0.5',dst='10.0.0.2')/UDP(sport=4001,dport=9000)/Raw('hello'), iface='tap_in', count=5)" // скрипт отправки пакетов, можно менять
```