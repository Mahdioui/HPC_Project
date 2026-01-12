import numpy as np
import matplotlib.pyplot as plt
import matplotlib.animation as animation
import glob
import os
import re

# Configuration
DATA_PATTERN = "output_step_*.bin"
CONFIG_FILE = "config/default.conf"

def load_config():
    width, height = 200, 200 # Defaults
    # Try default config
    if os.path.exists(CONFIG_FILE):
        with open(CONFIG_FILE, 'r') as f:
            for line in f:
                if "WIDTH" in line: width = int(line.split("=")[1])
                if "HEIGHT" in line: height = int(line.split("=")[1])
    # Try dashboard config if default not found or as fallback? 
    # Actually dashboard writes to config/dashboard.conf, let's check that too if default doesn't exist?
    # But usually we run one or the other. Let's stick to simple logic: 
    # If dashboard.conf is newer, maybe use that? 
    # For now, let's just default to check default.conf then dashboard.conf
    
    if os.path.exists("config/dashboard.conf"):
         with open("config/dashboard.conf", 'r') as f:
            for line in f:
                if "WIDTH" in line: width = int(line.split("=")[1])
                if "HEIGHT" in line: height = int(line.split("=")[1])
                
    return width, height

def read_step(filename, width, height):
    # Binary read
    try:
        data = np.fromfile(filename, dtype=np.float64)
        if data.size == width * height:
            return data.reshape((height, width))
        else:
            # Fallback or error
            print(f"Warning: File {filename} size {data.size} does not match grid {width}x{height}")
            return np.zeros((height, width))
    except Exception as e:
        print(f"Error reading {filename}: {e}")
        return np.zeros((height, width))

def get_step_number(filename):
    match = re.search(r'output_step_(\d+).bin', filename)
    if match:
        return int(match.group(1))
    return -1

def main():
    files = glob.glob(DATA_PATTERN)
    files.sort(key=get_step_number)
    
    if not files:
        print("No output files found matching pattern:", DATA_PATTERN)
        return

    print(f"Found {len(files)} steps.")
    
    width, height = load_config()
    print(f"Using Grid Size: {width}x{height}")

    # Read first frame to setup plot
    first_frame = read_step(files[0], width, height)
    
    fig, ax = plt.subplots(figsize=(10, 8))
    
    # Colormap:
    # -2 (Burnt) -> Black
    # -1 (Burning) -> Red
    # 0 (Empty) -> White
    # >0 (Tree) -> Green
    
    # Custom discrete colormap
    from matplotlib.colors import ListedColormap, BoundaryNorm
    
    # We map values for visualization
    # We'll normalize data manually or use a map
    # -2 -> 0
    # -1 -> 1
    # 0  -> 2
    # >0 -> 3
    
    cmap = ListedColormap(['black', 'red', 'white', 'forestgreen'])
    bounds = [-2.5, -1.5, -0.5, 0.5, 2.0] # Borders between states
    norm = BoundaryNorm(bounds, cmap.N)
    
    # We need to preprocess data for this specific map to work simply with scalar values?
    # Or just use the raw values if we can.
    # Raw: -2, -1, 0, [0.01-1.0]
    # If we map >0 to 1 for just "Tree" state, it becomes easier.
    
    def prepare_data(raw_data):
        d = raw_data.copy()
        d[d > 0] = 1.0 # Tree
        # Now we have -2, -1, 0, 1
        return d
        
    imd = prepare_data(first_frame)
    # Using specific values: -2, -1, 0, 1
    # Map colors:
    # -2: Black
    # -1: Red
    # 0: White
    # 1: Green
    
    cmap_simple = ListedColormap(['black', 'red', 'white', 'green'])
    # boundaries: -2.5, -1.5, -0.5, 0.5, 1.5
    bounds_simple = [-2.5, -1.5, -0.5, 0.5, 1.5]
    norm_simple = BoundaryNorm(bounds_simple, cmap_simple.N)

    im = ax.imshow(imd, cmap=cmap_simple, norm=norm_simple, animated=True)
    
    # Colorbar with ticks
    cbar = plt.colorbar(im, ax=ax, ticks=[-2, -1, 0, 1])
    cbar.ax.set_yticklabels(['Burnt', 'Fire', 'Empty', 'Tree'])
    
    title = ax.set_title(f"Step {get_step_number(files[0])}")
    
    def update(frame_idx):
        filename = files[frame_idx]
        raw = read_step(filename, width, height)
        data = prepare_data(raw)
        im.set_array(data)
        step_num = get_step_number(filename)
        title.set_text(f"Step {step_num}")
        return im, title

    ani = animation.FuncAnimation(fig, update, frames=len(files), interval=50, blit=True)
    
    print("Saving animation to simulation.mp4...")
    try:
        ani.save('simulation.mp4', writer='ffmpeg', fps=15)
        print("Saved.")
    except Exception as e:
        print(f"Could not save video (ffmpeg might be missing): {e}")
        print("Showing plot instead...")
        plt.show()

if __name__ == "__main__":
    main()
