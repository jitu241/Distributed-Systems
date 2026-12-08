# Distributed-Systems[README.md](https://github.com/user-attachments/files/36030477/README.md)
# 500 × 500 matrix multiplication over Python sockets

The coordinator generates two 500 × 500 matrices of integers from 0 to 9 using a fixed seed. It computes the full product locally and then computes the same product using TCP sockets.

In the two-system run, the coordinator computes the first 250 result rows. The worker receives the last 250 rows of matrix A and all of matrix B, then returns a 250 × 500 block. The coordinator joins the blocks in row order and checks that all 250,000 entries match the local result.

## Run on two computers

1. Put `main.py`, `worker.py`, and `common.py` in the same folder on both computers. Use Python 3.7 or later. No extra packages are required.
2. Connect both computers to the same Wi-Fi or LAN. Find the worker's local IPv4 address with `ipconfig` on Windows or `ip addr` on Linux. Allow incoming TCP on port 5000 on the worker if prompted.
3. Open a terminal in the project folder on the worker and run:

   ```powershell
   python worker.py
   ```

4. Open a terminal in the project folder on the coordinator and run the command below. Replace `192.168.1.15` with the worker's IPv4 address.

   ```powershell
   python main.py 192.168.1.15
   ```

For a custom port, run `python worker.py 5001` and append `5001` to the coordinator command. To send both halves to two separate workers, start `worker.py` on each and run `python main.py 192.168.1.15:5000 192.168.1.16:5000` with their addresses.

## Test on one computer

Run `python worker.py` in one terminal and `python main.py 127.0.0.1` in another. A successful run prints `Matrix size : 500 x 500` and `Results match : True` along with both timings and the speedup ratio.

The distributed timing includes connection setup, matrix transfer, multiplication, and combining the result blocks. Use the two-computer setup to measure performance over the LAN. A speedup above `1.00x` means the distributed run finished faster.
