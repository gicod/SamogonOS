import os
import shutil
Import("env")

def copy_firmware(source, target, env):
    # 1. Получаем имя платы (например, nodemcuv2)
    mcu_name = env["PIOENV"]
    
    # 2. Находим, где PlatformIO РЕАЛЬНО хранит скомпилированный бинарник
    # Обычно это .pio/build/имя_платы/firmware.bin
    build_dir = env.subst("$BUILD_DIR")
    prog_name = env.subst("${PROGNAME}")
    real_bin_path = os.path.join(build_dir, f"{prog_name}.bin")
    
    # Проверяем, существует ли уже настоящий .bin файл на диске
    if not os.path.exists(real_bin_path):
        return # Если компилятор еще не создал .bin, выходим и ждем следующего вызова
        
    # 3. Формируем путь назначения: firmware/[имя_микроконтроллера]
    output_dir = os.path.join("firmware", mcu_name)
    os.makedirs(output_dir, exist_ok=True)
    dst_file = os.path.join(output_dir, "firmware.bin")
    
    # 4. Копируем строго НАСТОЯЩИЙ .bin файл
    try:
        shutil.copy(real_bin_path, dst_file)
        print(f"\n[SUCCESS] Скопирован НАСТОЯЩИЙ бинарник: {dst_file} ({os.path.getsize(dst_file)} байт)\n")
    except Exception as e:
        print(f"\n[ERROR] Не удалось скопировать файл: {e}\n")

# Привязываем запуск к завершению сборки проекта
env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", copy_firmware)
