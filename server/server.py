from flask import Flask, request, jsonify
import tensorflow as tf
import numpy as np
from PIL import Image
import io
import socket

app = Flask(__name__)

# Load your TFLite model
model_path = "fruit_model_optimized.tflite"
interpreter = tf.lite.Interpreter(model_path=model_path)
interpreter.allocate_tensors()

input_details = interpreter.get_input_details()
output_details = interpreter.get_output_details()
input_size = input_details[0]['shape'][1]

print(f"Model loaded! Input size: {input_size}x{input_size}")


@app.route('/predict', methods=['POST'])
def predict():
    try:
        file = request.files['image']
        img = Image.open(io.BytesIO(file.read()))
        img = img.resize((input_size, input_size))
        img_array = np.array(img, dtype=np.float32) / 255.0
        img_array = np.expand_dims(img_array, axis=0)

        interpreter.set_tensor(input_details[0]['index'], img_array)
        interpreter.invoke()
        output = interpreter.get_tensor(output_details[0]['index'])
        infected = float(output[0][0])

        return jsonify({'infected': infected, 'healthy': 1 - infected})
    except Exception as e:
        return jsonify({'error': str(e)}), 500


@app.route('/', methods=['GET'])
def home():
    return "DEMETER Server is running. Send POST requests to /predict"


if __name__ == '__main__':
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.connect(("8.8.8.8", 80))
    ip = s.getsockname()[0]
    s.close()
    print(f"\n{'='*50}")
    print(f"DEMETER Server Started")
    print(f"{'='*50}")
    print(f"Server IP: {ip}")
    print(f"Port: 5000")
    print(f"Update ESP32 code with: http://{ip}:5000/predict")
    print(f"{'='*50}\n")
    app.run(host='0.0.0.0', port=5000, debug=False)
