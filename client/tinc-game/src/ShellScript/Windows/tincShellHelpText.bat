@echo tinc-game shell
@echo     network: %networkName%
@echo     ip: %arpInterface%
@echo type command
@echo     t as  tinc -n %networkName%
@echo     n as  tinc ... dump reachable nodes
@echo     nn as  tinc ... dump nodes
@echo     e as  tinc ... dump edges
@echo     c as  tinc ... dump connections
@echo     s as  tinc ... dump subnets
@echo     a as  arp -a -N %arpInterface%
@echo     h as  show this help
