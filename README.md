When you receive a Computer Networks question like this **Static Routing and Subnetting lab**, the first thing you should do is **understand the network topology and plan the IP addresses before opening the router configuration commands.**

Do not start typing commands immediately. If your IP addressing is wrong, the whole network can fail.

I'll teach you step by step using your uploaded INSY 229 Lab 3.4 assignment, as if we are doing it together in Cisco Packet Tracer.

# **Step 1: Understand what the question is asking**

First, read the question and identify three things:

1. **How many routers?** 4 routers (R1, R2, R3, R4).
2. **How many LANs?** 6 LANs.
3. **What is the given network address?** `172.20.10.0/24`.

Look at the topology diagram on page 1.

[Routing statisch gegen RIP - Administrator](https://images.openai.com/static-rsc-4/d_-xzcfTkz6rqBwZ55K5SeJQceCmCdM3czn3KJWGUofHsOrzCA85Owd8J3xr14-Y-GKpsDzHYT5j_DzoO480epCFsTexaZWoYZuccFkFLh3Bphu9JGhkqJG75CCnhfY7C8fk6YrYFYuY8Sp14UaE_TY7yfCwKk43RByYPLeKLt8?purpose=inline)

[administrator.de](https://administrator.de/forum/routing-statisch-gegen-rip-263668.html?utm_source=chatgpt.com)

You should understand this structure:

- R1 connects LAN 1 and LAN 2.
- R2 connects LAN 3.
- R3 connects LAN 4 and LAN 5.
- R4 connects LAN 6.
- The four routers are connected in a square.

**Why is this important?**

Because before configuring anything, you need to know which router owns each LAN and which routers are connected to each other.

# **Step 2: Start with subnetting (the most important part)**

The question gives you:

`172.20.10.0/24`

Your first calculation is to determine how many IP addresses each LAN needs.

Look at page 3:

| LAN   | Hosts needed |
| ----- | ------------ |
| LAN 1 | 27           |
| LAN 2 | 14           |
| LAN 3 | 30           |
| LAN 4 | 21           |
| LAN 5 | 9            |
| LAN 6 | 18           |

There are also four serial links, each needing two IP addresses.

**How do you choose the subnet mask?**

Use this formula:

\\[ 2^h-2 \geq \text{Required hosts} \\]

Where `h` is the number of host bits.

For example, LAN 1 needs 27 hosts.

- \\(2^4-2=14\\) — not enough.
- \\(2^5-2=30\\) — enough.

Therefore:

- Host bits = 5.
- Prefix = 32 − 5 = `/27`.
- Subnet mask = `255.255.255.224`.

For serial links, you need two usable IP addresses:

- \\(2^2-2=2\\).
- Prefix = `/30`.
- Subnet mask = `255.255.255.252`.



Remember

&#x20;LANs use `/27`, while serial links use `/30` in this assignment.



# **Step 3: Divide the network into subnets**

Now that you know the masks, start allocating addresses.

The assignment tells you:

- LANs increase by 32.
- Serial links increase by 4.
- Start from `172.20.10.0`.

For example:

- LAN 1 starts at `.0`.
- LAN 2 starts at `.32`.
- LAN 3 starts at `.64`.
- LAN 4 starts at `.96`.

Continue until you finish all six LANs. Then allocate the four serial links.

Here is the completed table from page 3:

| Subnet | Network ID | Usable host range | Broadcast |
| ------ | ---------- | ----------------- | --------- |
| LAN 1  | .0         | .1 – .30          | .31       |
| LAN 2  | .32        | .33 – .62         | .63       |
| LAN 3  | .64        | .65 – .94         | .95       |
| LAN 4  | .96        | .97 – .126        | .127      |
| LAN 5  | .128       | .129 – .158       | .159      |
| LAN 6  | .160       | .161 – .190       | .191      |
| Link A | .192       | .193 – .194       | .195      |
| Link B | .196       | .197 – .198       | .199      |
| Link C | .200       | .201 – .202       | .203      |
| Link D | .204       | .205 – .206       | .207      |

All addresses above belong to `172.20.10.x`.

**How did I get LAN 2?**

1. LAN 1 starts at `.0`.
2. Its block size is 32.
3. Add 32: `.0 + 32 = .32`.
4. Therefore, LAN 2 network ID is `172.20.10.32`.
5. First usable is `.33`.
6. Last usable is `.62`.
7. Broadcast is `.63`.

Use exactly the same method for the remaining LANs.

# **Step 4: Build the topology in Cisco Packet Tracer**

Now open Cisco Packet Tracer.

Follow these steps:

1. Drag four 1941 routers onto your workspace.
2. Rename them R1, R2, R3 and R4.
3. Add a HWIC-2T serial module to each router.
4. Add six 2960 switches.
5. Add ten PCs and two laptops.
6. Connect each LAN using Copper Straight-Through cables.
7. Connect the routers using Serial DCE cables.

Your connections should follow this pattern:

[Soal Cisco Packet Tracer Dan Jawabannya / Latihan Soal Beserta Jawaban Ulangan Asj Kelas 11 Rasmakom - 25 contoh soal dan pembahasan sistem gerak makhluk hidup dan benda latso 8101. - bukubelajarus](https://images.openai.com/static-rsc-4/QySEuhHfBbcqE231-NDHlk3QrN0bGJubhqfh9m6dTyTbKHBT-RVYHF2atyhCp-eg6rktIBUB9LwksdclhAGloCcvEZce0WUoHkK019BBmQIOF9bi9toxDGuPsBM-V_AopeGO0EGtEw4q-hFMHd5iAp6D-iDatzftJ2Yje_ZA7w8?purpose=inline)

[bukubelajarus.blogspot.com](https://bukubelajarus.blogspot.com/2021/09/soal-cisco-packet-tracer-dan-jawabannya.html?utm_source=chatgpt.com)

| Link | Router connection     |
| ---- | --------------------- |
| A    | R1 S0/1/0 → R2 S0/1/1 |
| B    | R2 S0/1/0 → R3 S0/1/1 |
| C    | R3 S0/1/0 → R4 S0/1/1 |
| D    | R1 S0/1/1 → R4 S0/1/0 |

Important: Install the serial module while the router is powered off.

The assignment gives the full cable instructions on page 2.

# **Step 5: Assign IP addresses to router interfaces**

This is where you start configuring the routers.

First, understand this rule:

- A router's LAN interface receives the first usable IP of its LAN.
- On a serial link, the smaller-numbered router receives the first usable IP.

For example:

LAN 1:

- Network: `172.20.10.0`
- Router R1: `172.20.10.1`
- Laptop0: `172.20.10.2`

Link A:

- Network: `172.20.10.192`
- R1: `172.20.10.193`
- R2: `172.20.10.194`

Here is the completed router addressing table:

| Router | Interface | IP address | Mask |
| ------ | --------- | ---------- | ---- |
| R1     | G0/0      | .1         | /27  |
| R1     | G0/1      | .33        | /27  |
| R1     | S0/1/0    | .193       | /30  |
| R1     | S0/1/1    | .205       | /30  |
| R2     | G0/0      | .65        | /27  |
| R2     | S0/1/0    | .197       | /30  |
| R2     | S0/1/1    | .194       | /30  |
| R3     | G0/0      | .97        | /27  |
| R3     | G0/1      | .129       | /27  |
| R3     | S0/1/0    | .201       | /30  |
| R3     | S0/1/1    | .198       | /30  |
| R4     | G0/0      | .161       | /27  |
| R4     | S0/1/0    | .206       | /30  |
| R4     | S0/1/1    | .202       | /30  |

The full IP address is always `172.20.10.` followed by the number in the table.

**How to configure R1**

Click R1 → CLI.

Type:

```
enable
configure terminal
hostname R1

interface gigabitEthernet0/0
ip address 172.20.10.1 255.255.255.224
no shutdown
exit

interface gigabitEthernet0/1
ip address 172.20.10.33 255.255.255.224
no shutdown
exit

interface serial0/1/0
ip address 172.20.10.193 255.255.255.252
clock rate 2000000
no shutdown
exit

interface serial0/1/1
ip address 172.20.10.205 255.255.255.252
clock rate 2000000
no shutdown
exit

end
show ip interface brief
```

Repeat the same process for R2, R3 and R4, using their respective IP addresses.

Important:

- `hostname` names the router.
- `interface` selects the port.
- `ip address` assigns an IP address.
- `no shutdown` activates the port.
- `clock rate` provides timing on the DCE serial end only.

The four DCE interfaces in this assignment are:

- R1 S0/1/0
- R1 S0/1/1
- R2 S0/1/0
- R3 S0/1/0

**Check your work:**

```
show ip interface brief
```

You want to see `up/up` for all connected interfaces.

# **Step 6: Configure the PCs and laptops**

Now give every computer an IP address.

Click a PC:

1. Desktop.
2. IP Configuration.
3. Select Static.
4. Enter IP address.
5. Enter subnet mask.
6. Enter default gateway.

Use this table:

| Device  | IP address | Gateway |
| ------- | ---------- | ------- |
| Laptop0 | .2         | .1      |
| Laptop1 | .30        | .1      |
| PC0     | .34        | .33     |
| PC1     | .62        | .33     |
| PC2     | .66        | .65     |
| PC3     | .94        | .65     |
| PC4     | .98        | .97     |
| PC5     | .126       | .97     |
| PC6     | .130       | .129    |
| PC7     | .158       | .129    |
| PC8     | .162       | .161    |
| PC9     | .190       | .161    |

For every computer:

- Subnet mask: `255.255.255.224`
- Gateway: use the value in the table.

For example, Laptop0:

```
IP Address:      172.20.10.2
Subnet Mask:     255.255.255.224
Default Gateway: 172.20.10.1
```

**Test before moving forward.**

From Laptop0, open Command Prompt:

```
ping 172.20.10.1
```

If you receive replies, Laptop0 can communicate with its router.

Repeat the gateway ping test for the other computers.

Do not proceed to static routing until the local gateway tests work.

# **Step 7: Configure static routing**

Important exam concept

This is the final major configuration step.

So far:

- PCs can communicate with their own router.
- Routers have their IP addresses.
- Routers are physically connected.

But R1 does not automatically know how to reach LAN 3, LAN 4, LAN 5, etc.

**Static routing tells each router where to send traffic when the destination is in another network.**

First, understand this command:

```
ip route NETWORK_ADDRESS SUBNET_MASK NEXT_HOP
```

For example:

```
ip route 172.20.10.64 255.255.255.224 172.20.10.194
```

Meaning:

- `172.20.10.64`: Destination LAN 3.
- `255.255.255.224`: LAN 3 subnet mask.
- `172.20.10.194`: Send the traffic to R2.

Why R2? Because R2 is directly connected to R1 through Link A.

## **7.1 Configure R1**

R1 already knows LAN 1, LAN 2, Link A and Link D.

It needs four additional routes:

```
enable
configure terminal

ip route 172.20.10.64 255.255.255.224 172.20.10.194
ip route 172.20.10.96 255.255.255.224 172.20.10.194
ip route 172.20.10.128 255.255.255.224 172.20.10.194
ip route 172.20.10.160 255.255.255.224 172.20.10.206

end
```

Notice that:

- LAN 3, 4 and 5 go through R2.
- LAN 6 goes through R4.

## **7.2 Configure R2**

R2 needs five routes:

```
enable
configure terminal

ip route 172.20.10.0 255.255.255.224 172.20.10.193
ip route 172.20.10.32 255.255.255.224 172.20.10.193
ip route 172.20.10.96 255.255.255.224 172.20.10.198
ip route 172.20.10.128 255.255.255.224 172.20.10.198
ip route 172.20.10.160 255.255.255.224 172.20.10.193

end
```

## **7.3 Configure R3**

R3 needs four routes:

```
enable
configure terminal

ip route 172.20.10.0 255.255.255.224 172.20.10.197
ip route 172.20.10.32 255.255.255.224 172.20.10.197
ip route 172.20.10.64 255.255.255.224 172.20.10.197
ip route 172.20.10.160 255.255.255.224 172.20.10.202

end
```

## **7.4 Configure R4**

R4 needs five routes:

```
enable
configure terminal

ip route 172.20.10.0 255.255.255.224 172.20.10.205
ip route 172.20.10.32 255.255.255.224 172.20.10.205
ip route 172.20.10.64 255.255.255.224 172.20.10.205
ip route 172.20.10.96 255.255.255.224 172.20.10.201
ip route 172.20.10.128 255.255.255.224 172.20.10.201

end
```

**Important:** The next hop must be the IP address of your neighbouring router, not the destination PC or the router at the far end.

# **Step 8: Check your static routes**

On every router, type:

```
show ip route
```

Look for routes marked with `S`.

Your expected results:

| Router    | Static routes |
| --------- | ------------- |
| R1        | 4             |
| R2        | 5             |
| R3        | 4             |
| R4        | 5             |
| **Total** | **18**        |

If you see the correct routes, your static routing configuration is in place.

# **Step 9: Test communication between different LANs**

Now test whether the entire network works.

Go to Laptop0 → Desktop → Command Prompt.

Test these addresses:

```
ping 172.20.10.34
ping 172.20.10.66
ping 172.20.10.98
ping 172.20.10.130
ping 172.20.10.162
```

These are:

- PC0 (LAN 2)
- PC2 (LAN 3)
- PC4 (LAN 4)
- PC6 (LAN 5)
- PC8 (LAN 6)

Expected result

You should receive:

```
Reply from 172.20.10.x
```

A timeout on the first ping can be normal because of ARP resolution. Try again.

# **Step 10: Understand tracert**

Your lecturer also wants you to demonstrate:

```
tracert 172.20.10.98
```

This tests the path from Laptop0 to PC4.

Expected path:

## **Laptop0 → PC4**

1. **Laptop0** — Source device.
2. **R1** — Default gateway.
3. **R2** — Next router.
4. **R3** — Router connected to LAN 4.
5. **PC4** — Destination.

Why does tracert to PC4 show two routers, but to PC2 only one?

- PC2 is directly connected to R2, so the path from Laptop0 is R1 → R2.
- PC4 is connected to R3, so the path is R1 → R2 → R3.

# **Your complete working order**

This is the order I want you to memorize whenever you receive a subnetting and static routing practical.

## **Computer Networks practical checklist**

**Your progress**

# **0/14**

Read the question and understand the topology.

Identify routers, switches, LANs and serial links.

Calculate the subnet masks.

Calculate Network ID, Host Range and Broadcast ID.

Build the topology in Packet Tracer.

Assign IP addresses to router interfaces.

Configure clock rate on DCE interfaces.

Configure IP addresses and gateways on PCs.

Ping each PC's own gateway.

Configure static routes on all routers.

Check routes using show ip route.

Ping devices in other LANs.

Test the path using tracert.

Save the Packet Tracer file and screenshots.

Reset checklist

## **Let's practise before doing the whole assignment**

I don't want you to just copy commands. I want you to understand how to solve these questions yourself during your examination.

Let's start with one small question.

Practice question 1

**Suppose a LAN requires 27 usable host addresses. Which subnet mask should you choose?**

/29 — 255.255.255.248

/28 — 255.255.255.240

/27 — 255.255.255.224

/26 — 255.255.255.192

Check answer



Once you understand this calculation, the rest of subnetting becomes much easier.