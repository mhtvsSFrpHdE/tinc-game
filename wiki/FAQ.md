## Client FAQ

### Auto connect multiple network, DHCP or static IP doesn't work
User report auto connect multiple network,  
then either DHCP not work or static IP is not work, can't get both together.

Investigate result is if you have other VPN service  
they may temporary clear static IP configuration from TAP Win32 device on connect for unknown reason, DHCP is not getting affected

Add this command to `<tinc game install dir>\networks\<network name>\tinc-up.bat`
```
netsh interface ip set address name="<interface name>" static <ip> <mask>
```
For example
```
netsh interface ip set address name="Ethernet 2" static 10.20.30.4 255.255.255.0
```
Stop and connect the network that use static ip again for setting to apply,  
you may consider remove static ip configuration from Windows network properties  
because now it's managed by `tinc-up.bat`

### About Windows XP
- HTTPS doesn't work (wontfix)  
  HTTPS and TLS related things rely on OS certificates  
  and Windows XP is not supported by Microsoft long time ago.
- Install tap device require agree multiple times (wontfix)  
  XP 2001 is "Continue Anyway" button, just keep clicking on button to install.
