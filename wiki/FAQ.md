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
Tinc Game support Windows XP and NOT require SP3 to run  
but we don't test frequently on XP, submit a issue if you meet something

#### HTTPS doesn't work (ALL)  
HTTPS and TLS related things rely on OS certificates  
and Windows XP is not supported by Microsoft long time ago.

#### Install virtual network adapter require agree multiple times (2001)  
XP 2001 is "Continue Anyway" button, just keep clicking on button to install.

#### Open Rename virtual network adapter takes very long time (2001/SP3)
XP is just act like that, nothing Tinc Game can do.

#### Rename network adapter cause virtual network adapter no longer work (2001/SP3)  
1. Uninstall all virtual network adapter
2. Open regedit.exe and go to  
  `HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control\Network\{4D36E972-E325-11CE-BFC1-08002BE10318}`
3. Find all `{<Registry key>}\Connection\Name` that ever been a virtual network adapter  
  But currently have been uninstalled from system  
  Can also guess by using `PnpInstanceID: ROOT\NET\000<number>`
4. Right click on each founded `{<Registry Key>}`, Delete them  
  If you delete wrong network adapter key, mostly is safe,  
  will just lost IP configuration on that network adapter
5. Install new virtual network adapter, Rename,  
  back to Tinc Game, Refresh and it should work now

### Cyberattack hint
Tinc Game assume there is no gateway on virtual network adapter  
if so, DHCP server must be hijacked and distributing fake gateways  
cause packets that not belong to tinc network being sent to tinc network  
and visible to hackers in the end

What can be tolerated to be visible are regular LAN game traffic and online P2P game traffic  
these basically are just character 3D axias and no means to hackers

Details: [ARP attack experiment](https://github.com/mhtvsSFrpHdE/tinc-game/blob/main/wiki/ARP%20attack%20experiment.md)

If you really want to have gateway on virtual network adapter  
and you sure what you're doing, go to [How to use tinc directly](https://github.com/mhtvsSFrpHdE/tinc-game/blob/main/wiki/How%20to%20use%20tinc%20directly.md)
