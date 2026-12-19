with open("fruit_model_optimized.tflite", "rb") as f:
    data = f.read()

with open("model.h", "w") as f:
    f.write("#ifndef MODEL_H\n")
    f.write("#define MODEL_H\n\n")

    f.write("const unsigned char fruit_model_tflite[] = {\n")

    for i, byte in enumerate(data):
        if i % 12 == 0:
            f.write("    ")

        f.write(f"0x{byte:02x},")

        if i % 12 == 11:
            f.write("\n")
        else:
            f.write(" ")

    f.write("\n};\n\n")

    f.write(
        f"const unsigned int fruit_model_tflite_len = {len(data)};\n\n"
    )

    f.write("#endif\n")

print("model.h generated successfully!")