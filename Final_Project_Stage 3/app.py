import streamlit as st
import pandas as pd
import json
import paho.mqtt.client as mqtt
import joblib
import time

# =======================================================
# LOAD AI MODEL (AI menentukan BUZZER ON/OFF)
# =======================================================
model = joblib.load("buzzer_model.pkl")

# =======================================================
# SESSION STATE
# =======================================================
if "latest_data" not in st.session_state:
    st.session_state.latest_data = {"suhu": 0, "kelembapan": 0, "gerakan": 0}

if "mqtt_connected" not in st.session_state:
    st.session_state.mqtt_connected = False

# =======================================================
# MQTT CALLBACK
# =======================================================
def on_message(client, userdata, msg):
    try:
        payload = json.loads(msg.payload.decode())
        st.session_state.latest_data = payload
    except:
        pass

# =======================================================
# MQTT CONNECT
# =======================================================
def mqtt_connect():
    client = mqtt.Client()
    client.on_message = on_message
    client.connect("broker.hivemq.com", 1883, 60)
    client.subscribe("sic/dibimbing/DEVA/Alvaro/pub/dht")
    client.loop_start()
    return client

# =======================================================
# UI
# =======================================================
st.title("📡 IoT Dashboard + AI Model (NO IF-ELSE VERSION)")

if not st.session_state.mqtt_connected:
    mqtt_connect()
    st.session_state.mqtt_connected = True
    st.success("MQTT Connected!")

st.write("---")

# =======================================================
# AMBIL DATA SENSOR
# =======================================================
data = st.session_state.latest_data

suhu = data["suhu"]
kelembapan = data["kelembapan"]
gerakan = data["gerakan"]

# =======================================================
# AI PREDIKSI TANPA IF-ELSE
# AI akan memberi: "BUZZER ON" atau "BUZZER OFF"
# =======================================================
input_ai = [[suhu, kelembapan, gerakan]]
ai_output = model.predict(input_ai)[0]     # langsung string
# contoh output → "BUZZER ON"

# =======================================================
# TAMPILKAN UI MENGGUNAKAN CARD
# =======================================================
col1, col2, col3 = st.columns(3)

with col1:
    st.markdown("""
    <div style="padding:20px; background:#222; border-radius:20px; text-align:center;">
        <h3 style='color:white;'>🌡 Suhu</h3>
        <h1 style='color:#00ffea;'>""" + str(suhu) + """ °C</h1>
    </div>
    """, unsafe_allow_html=True)

with col2:
    st.markdown("""
    <div style="padding:20px; background:#222; border-radius:20px; text-align:center;">
        <h3 style='color:white;'>💧 Kelembapan</h3>
        <h1 style='color:#00ffea;'>""" + str(kelembapan) + """ %</h1>
    </div>
    """, unsafe_allow_html=True)

with col3:
    st.markdown("""
    <div style="padding:20px; background:#222; border-radius:20px; text-align:center;">
        <h3 style='color:white;'>🕵 Gerakan</h3>
        <h1 style='color:#00ffea;'>""" + str(gerakan) + """</h1>
    </div>
    """, unsafe_allow_html=True)

# =======================================================
# CARD AI OUTPUT (TANPA IF-ELSE)
# =======================================================
st.markdown("""
<div style="padding:30px; background:#000; border-radius:20px; text-align:center; margin-top:20px">
    <h2 style="color:white;">🤖 AI Output</h2>
    <h1 style="color:yellow;">""" + ai_output + """</h1>
</div>
""", unsafe_allow_html=True)

# =======================================================
# LOOP REFRESH OTOMATIS
# =======================================================
time.sleep(0.5)
st.rerun()
