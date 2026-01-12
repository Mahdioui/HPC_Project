import streamlit as st
import subprocess
import os
import glob
import time
import numpy as np

# Configuration
CONFIG_FILE = "config/dashboard.conf"
EXECUTABLE = "fire_sim"
OUTPUT_PATTERN = "output_step_*.bin"

st.set_page_config(page_title="🔥 Forest Fire Simulation", layout="wide")

def run_simulation(width, height, density, intensity, steps):
    # Ensure config dir exists
    os.makedirs("config", exist_ok=True)
    
    # Write config file
    with open(CONFIG_FILE, "w") as f:
        f.write(f"WIDTH={width}\n")
        f.write(f"HEIGHT={height}\n")
        f.write(f"DENSITY={density}\n")
        f.write(f"INTENSITY={intensity}\n")
        f.write(f"IGNITION_X={width//2}\n")
        f.write(f"IGNITION_Y={height//2}\n")
        f.write(f"STEPS={steps}\n")
        f.write("PROBABILITY_BASE=1.0\n") 

    # Clean old outputs
    for f in glob.glob(OUTPUT_PATTERN):
        os.remove(f)

    # Run MPI command
    # If on Windows, we likely need to use WSL's mpirun
    with st.spinner('Running Simulation...'):
        try:
            # Construct command string for bash
            # Use absolute path to mpirun to be safe
            mpirun_path = "/home/salma/miniconda3/bin/mpirun"
            mpirun_cmd = f"{mpirun_path} -np 4 ./{EXECUTABLE} {CONFIG_FILE}"
            
            if os.name == 'nt':
                # Run inside WSL login shell via bash -c
                # Quote PATH to handle spaces/parentheses in Windows paths
                cmd = ["wsl", "bash", "-c", f"export PATH=\"/home/salma/miniconda3/bin:$PATH\" && {mpirun_cmd}"]
            else:
                cmd = ["mpirun", "-np", "4", f"./{EXECUTABLE}", CONFIG_FILE]

            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                st.error(f"Simulation failed:\n{result.stderr}")
            else:
                st.success("Simulation completed!")
        except FileNotFoundError:
            st.error("mpirun or executable not found. Make sure you built the project (`make`) and have MPI installed.")

def load_data(step, width, height):
    filename = f"output_step_{step:03d}.bin"
    if os.path.exists(filename):
        # Read binary data
        data = np.fromfile(filename, dtype=np.float64)
        if data.size == width * height:
            return data.reshape((height, width))
    return None

def render_grid(data):
    # Map values to emojis
    # -2: Burnt (Ash)
    # -1: Burning (Fire)
    # 0: Empty
    # >0: Tree
    
    lines = []
    rows, cols = data.shape
    
    # To avoid rendering too much text, we might limit view or zoom
    # But for "little fire emoji", text based grid is fun.
    
    # Optimization: Use a list of strings and join
    for r in range(rows):
        line_chars = []
        for c in range(cols):
            val = data[r, c]
            if val == -2.0:
                line_chars.append("⬛") # Burnt
            elif val == -1.0:
                 # Intensity visualization could be done here if we had detailed state
                 # But standard is just burning.
                 line_chars.append("🔥") 
            elif val == 0.0:
                line_chars.append("⬜") # Empty
            else:
                # Tree: Could vary based on density/health logic if available
                line_chars.append("🌲")
        lines.append("".join(line_chars))
    
    return "\n".join(lines)

# --- UI Layout ---

st.title("🔥 HPC Forest Fire Simulation")

with st.sidebar:
    st.header("Controls")
    
    forest_density = st.slider("Forest Density", 0.0, 1.0, 0.7, help="Higher density = more trees")
    fire_intensity = st.slider("Fire Intensity", 0.0, 1.0, 0.5, help="Affects spread probability")
    
    st.markdown("---")
    st.subheader("Grid Settings")
    # Keep grid small for emoji visualization performance
    grid_size = st.slider("Grid Size (NxN)", 20, 100, 50)
    steps = st.number_input("Simulation Steps", min_value=10, max_value=1000, value=100)
    
    if st.button("Run Simulation", type="primary"):
        run_simulation(grid_size, grid_size, forest_density, fire_intensity, steps)

# Visualization Area
st.header("Visualization")

# Check for results
files = glob.glob(OUTPUT_PATTERN)
if files:
    total_steps = len(files)
    if total_steps > 0:
        step_slider = st.slider("Time Step", 1, total_steps, 1)
        
        # Need to know width/height to reshape binary data
        # Let's read config file if exists
        w, h = grid_size, grid_size
        if os.path.exists(CONFIG_FILE):
             with open(CONFIG_FILE) as f:
                 for line in f:
                     if "WIDTH" in line: w = int(line.split("=")[1])
                     if "HEIGHT" in line: h = int(line.split("=")[1])

        data = load_data(step_slider, w, h)
        if data is not None:
            # Calculate stats
            total_cells = data.size
            burnt = np.sum(data == -2.0)
            burning = np.sum(data == -1.0)
            trees = np.sum(data > 0.0)
            
            # Metrics
            m1, m2, m3 = st.columns(3)
            m1.metric("Trees Remaining 🌲", f"{trees/total_cells*100:.1f}%")
            m2.metric("Active Fire 🔥", f"{burning}")
            m3.metric("Burnt Area ⬛", f"{burnt/total_cells*100:.1f}%")
            
            st.markdown("### Grid State")
            
            # Center the grid
            col1, col2, col3 = st.columns([1, 3, 1])
            with col2:
                # Display using monospace font
                st.text(render_grid(data))
                # Alternatively use markdown with HTML for tighter spacing if needed
                # st.markdown(f"<div style='font-family: monospace; line-height: 1em;'>{render_grid(data).replace(chr(10), '<br>')}</div>", unsafe_allow_html=True)
                
            st.info(f"Viewing Step {step_slider} of {total_steps}")
            
    else:
        st.warning("No output files found. Run the simulation first.")
else:
    st.info("Configure parameters and click 'Run Simulation' to start.")

