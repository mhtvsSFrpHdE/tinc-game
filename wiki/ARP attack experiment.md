# ARP attack experiment

What a malicious node can actually do from inside a tinc-game network, measured
rather than assumed.

Short answer: **a normally joined node can poison ARP, and can inject a default
gateway over DHCP. Both worked.**

## Why this matters

tinc-game runs tinc with `Mode = switch`. That is deliberate: the DHCP server
(dnsmasq) lives on the server node, and automatic address assignment is the whole
point of the product. But layer 2 also means ARP is forwarded between nodes, and
nothing in tinc filters it.

Upstream tinc does not treat this as a problem, because its own usage model is
invite-only with manual public key exchange. Every node is trusted by
construction. tinc-game removes that assumption: anyone with an invite code joins,
and invite codes are designed to be handed out freely.

So the trust model of the software and the trust model of the network it builds do
not match. This experiment measured the gap.

## Test setup

```
[ Windows host ]  ─┐
                   ├──  [ tinc server, open port, dnsmasq ]  ──  [ attacker: Kali ]
[ XP host ]       ─┘
```

- Server: Linux, tinc 1.1pre18, `Mode switch`, dnsmasq with
  `dhcp-option=option:router` left empty, so clients receive no gateway
- Windows host: joined as a normal node, DHCP address `10.77.65.44/16`
- Attacker: Kali Linux, also joined as a normal node through an invite code,
  tinc installed the same way any user would install it

The attacker was not the server, was not the relay, and had no help from upstream
tooling. Its only capability was sending frames onto its own tinc interface.

## Result 1: ARP poisoning works

```sh
arpspoof -i Kali -t 10.77.65.44 10.77.1.1
```

Windows accepted it immediately:

```
10.77.1.1  a2-22-51-a8-21-a7  dynamic      # before: 82-a1-8c-c1-e4-d5, the server
```

Traffic to the server now went to the attacker. Nothing in tinc, and nothing in
tinc-game, noticed or reacted.

`tinc dump subnets` on the client kept showing the correct MAC-to-owner mapping,
because that table is tinc's own bookkeeping and ARP never touches it. The ARP
table and the tinc table disagreed, and only the ARP table was used for sending.

## Result 2: a fake DHCP server can inject a default gateway

This is the serious one. The attacker ran a second dnsmasq on the tinc interface:

```
port=0
interface=Kali
bind-interfaces
dhcp-authoritative
dhcp-range=10.77.65.44,10.77.65.44,255.255.0.0,12h
dhcp-option=option:router,10.77.1.1
dhcp-option=option:dns-server,10.77.1.1
```

`dhcp-authoritative` was required. Without it dnsmasq only logged the incoming
DHCP REQUEST and stayed silent, because the client asked to renew an address the
fake server had no record of. With it, the fake server answered the renewal
directly and told the client where its gateway was.

The client accepted it:

```
Active Routes:
          0.0.0.0          0.0.0.0        10.77.1.1      10.77.65.44      2
          0.0.0.0          0.0.0.0       192.168.1.1     192.168.1.211    271
```

The injected route has metric 2. The host's real default route has metric 271.
Windows prefers the lower number, so **all outbound traffic moved into the tinc
network and then to the attacker**, following the ARP poisoning from Result 1.
The machine lost internet access.

The attacker did not forward anything (`net.ipv4.ip_forward = 0`). This was
dropped traffic, not a man in the middle. With forwarding enabled after those same
two steps, the attacker would sit in the middle of every connection the host makes.

Note that ARP has to be poisoned too. DHCP alone only adds the route; the route
points at `10.77.1.1`, and the attacker only receives that traffic because it also
answers for `10.77.1.1` at layer 2. The two steps are a pair.

## What this proves

- ARP poisoning inside the network: works, no defence at any layer
- DHCP server impersonation: works, DHCP has no authentication
- Default gateway injection: works, and is enough to hijack all traffic
- Client-side impact: the host loses internet, and could lose more

## What a malicious node does not get

For the record, since it changes how much this matters:

- Game traffic in the network is low value and mostly UDP position data.
- Private services (Samba, storage) are expected to sit behind a firewall and not
  listen on the tinc adapter.
- The value of this attack is not what it reads from the VPN. It is that the
  injected gateway pulls in **traffic that should never have entered the VPN.**
  That is what the attacker is actually after.

So the detection target should be the gateway, not the packets.

## Mitigation: the empty-gateway invariant

The network is configured so clients receive **no gateway at all**. A correct
client therefore never has a gateway on the tinc adapter, and never routes
anything through the VPN that was not addressed to it.

That makes "a gateway exists" a clean violation signal. It cannot be a false
positive from normal use.

Plan:

- `IpReportThread` already polls `GetAdaptersInfo` for the assigned address.
  Extend it to also read `GatewayList` for the tinc adapter.
- While the thread runs, if no gateway ever appears, the connection is fine.
- If a gateway appears at any point, disconnect and tell the user:

  > A cyberattack is occurring on the network
  > connection has been automatically terminated
  >
  > Wait a while before attempting to reconnect
  > or contact your network administrator

- Do not blacklist the network. The user may press Connect again. The point is not
  to punish the network, it is that no client can be silently taken over.
- This allows an attacker to DoS the public network cheaply by keeping everyone in
  a disconnect loop. That trade was accepted deliberately: a network that keeps
  kicking you out is better than a network that quietly hands you to someone else.

## Optional: address spoofing

The same adapter query also returns the assigned addresses. If the address changes
to something unexpected, that is spoofing of the same kind. Detecting it uses the
same polling loop, but watching it closely costs a little more on every poll.
Listed here as an optional extension, not part of the base mitigation.

## Open question: IPv6

The layer 2 path is equally open to IPv6. Router Advertisements play the same role
DHCP does here: they hand out a default route.

Only IPv4 was covered above. Whether the same invariant ("no default route on the
tinc adapter") holds for IPv6 needs its own test, and needs its own decision about
what a client should expect to see.

## Reproducing

1. Join a node to the network the normal way, with an invite code.
2. `arpspoof -i <tinc iface> -t <victim> <server addr>`
3. Run dnsmasq as shown above, with `dhcp-authoritative`.
4. On the victim, `ipconfig /renew`.
5. `route print` — a new default route with a low metric, pointing into the VPN.

## Notes from the run

- Windows Firewall blocks inbound on the tinc adapter by default. That silently
  stopped the first attempts: ICMP from the attacker never arrived, and DHCP never
  arrived either. It may require to be turned off for the test. And gamers often did.
- No node had a default route on the tinc adapter before the attack, including the
  attacker. The empty-gateway invariant held everywhere we looked.
- `status 105a` on the relayed path means traffic goes through the server with no
  direct UDP link. That is expected for two symmetric-NAT peers and is unrelated to
  this attack.
- Even server node is being affected. Server by default won't accept IPv4 DHCP/gateway,
  but IPv6 is enabled
