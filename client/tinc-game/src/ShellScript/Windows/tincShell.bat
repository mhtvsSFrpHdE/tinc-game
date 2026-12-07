@echo off
REM tinc-game tinc shell
REM     usage: cmd.exe /k tincShell.bat <network name> <dhcp assigned address>
cd /d %~dp0
set path=%~dp0bin\tinc;%path%

set networkName=%~1
set tincNetworkConfig=--config="%~dp0networks\%networkName%"

set arpInterface=%~2

REM load macros
doskey /macrofile=tincShellMacros.txt

REM command
set tincWithNetworkConfig=tinc %tincNetworkConfig%
set tincCommandDumpReachableNodes=tinc %tincNetworkConfig% dump reachable nodes
set tincCommandDumpNodes=tinc %tincNetworkConfig% dump nodes
set tincCommandDumpEdges=tinc %tincNetworkConfig% dump edges
set tincCommandDumpConnections=tinc %tincNetworkConfig% dump connections
set tincCommandDumpSubnets=tinc %tincNetworkConfig% dump subnets
set arpCommandByInterface=arp -a -N %arpInterface%
set tincShellHelpText=call "%~dp0tincShellHelpText.bat"

REM help
%tincShellHelpText%

@echo on
