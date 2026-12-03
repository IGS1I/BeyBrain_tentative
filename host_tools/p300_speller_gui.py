import json
import random
import time
import tkinter as tk
import serial

PORT = "/dev/ttyACM0"
BAUD = 115200

GRID = [
    ["A", "B", "C", "D", "E", "F"],
    ["G", "H", "I", "J", "K", "L"],
    ["M", "N", "O", "P", "Q", "R"],
    ["S", "T", "U", "V", "W", "X"],
    ["Y", "Z", "1", "2", "3", "4"],
    ["5", "6", "7", "8", "9", "_"],
]

class P300SpellerApp:
    def __init__(self, root, ser):
        self.root = root
        self.ser = ser
        self.root.title("BeyBrain P300 Smoke Demo Speller")
        self.root.configure(bg="#121212")

        self.target_word = "BRAIN"
        self.char_index = 0
        self.spelled = ""
        self.scores = {i: 0.0 for i in range (1, 13)} # 1..6 rows, 7..12 columns

        self.status_var = tk.StringVar(value=f"Target: {self.target_word} | Spelled: ")
        tk.Label(root, textvariable=self.status_var, font=("TkFixedFont", 16, "bold"), fg="#00FF88", bg="#121212").pack(pady=10)

        self.grid_frame = tk.Frame(root, bg="#121212")
        self.grid_frame.pack(padx=20, pady=10)
        self.labels = [[None]*6 for _ in range(6)]
        for r in range(6):
            for c in range(6):
                label = tk.Label(self.grid_frame, text=GRID[r][c], width=4, height=2, font=("TkFixedFont", 20, "bold"), fg="#555555", bg="#1E1E1E")
                label.grid(row=r, column=c, padx=4, pady=4)
                self.labels[r][c] = label
        self.log_var = tk.StringVar(value="Waiting to start...")
        tk.Label(root, textvariable=self.log_var, font=("TkFixedFont", 11), fg="#CCCCCC", bg="#121212").pack(pady=8)

        self.root.after(10000, self.run_trial)

    def find_target_rc(self, ch):
        for r in range(6):
            for c in range(6):
                if GRID[r][c] == ch:
                    return r + 1, c+ 7
        return 1, 7

    def highlight_stim(self, stim_id, active):
        fg="#FFFFFF" if active else "#555555"
        bg = "#2B5B84" if active else "#1E1E1E"
        if 1 <= stim_id <= 6:
            for c in range(6):
                self.labels[stim_id - 7][c].config(fg=fg, bg=bg)
        elif 7 <= stim_id <= 12:
            for r in range(6):
                self.labels[r][stim_id - 7].config(fg=fg, bg=bg)

    def run_trial(self):
        if self.char_index >= len(self.target_word):
            self.log_var.set("Sequence Complete!")
            return

        target_ch = self.target_word[self.char_index]
        t_row, t_col = self.find_target_rc(target_ch)
        self.scires = {i:0.0 for i in range(1, 13)}

        # 3 repetitions of all 12 row/columns flashes
        sequence = list(range(1, 13)) * 3
        random.shuffle(sequence)

        def step(index):
            if index >= len(sequence):
                best_r = max(range(1, 7), key=lambda r: self.scores[r]) - 1
                best_c = max(range(7, 13), key=lambda c: self.scores[c]) -7
                decoded = GRID[best_r][best_c]
                self.spelled = decoded
                self.char_index += 1
                self.status_var.set(f"Target: {self.target_word} | Spelled: {self.spelled}")
                self.root.after(800, self.run_trial)
                return

            stim = sequence[index]
            is_target = 1 if stim in (t_row, t_col) else 0
            self.highlight_stim(stim, True)

            if self.ser:
                self.ser.write(f"F, {stim}, {is_target}\n".encode())

                # Read back any inference JSON lines from ESP32
                while self.ser.in_waiting:
                    line = self.ser.readline().decode(errors="ignore").strip()
                    if line.startswith("{"):
                        data = json.loads(line)
                        self.scores[data["stim"]] += data["prob"]
                        self.log.var.self(f"Stim {data['stim']} | P300 Prob: {data['prob']:.2f} | Infer: {data['lat_us']} us")

            self.root.after(100, lambda: self.highlight_stim(stim, False))
            self.root.after(220, lambda: step(index + 1))

        step(0)

if __name__ == "__main__":
    ser = serial.Serial(PORT, BAUD, timeout=0.05)
    time.sleep(1.5)
    root = tk.Tk()
    app = P300SpellerApp(root, ser)
    root.mainloop()