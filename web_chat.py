import streamlit as st
import tempfile
import os
import subprocess
import time
from PIL import Image

# ==================== 配置路径 ====================
BASE_DIR = "/home/elf/work/Qwen2-VL-2B-RKLLM"
DEMO_DIR = os.path.join(BASE_DIR, "demo_Linux_aarch64")
DEMO_PATH = os.path.join(DEMO_DIR, "demo")
RKNN_PATH = os.path.join(BASE_DIR, "qwen2_vl_2b_vision_rk3588.rknn")
RKLLM_PATH = os.path.join(BASE_DIR, "qwen2-vl-2b-instruct_W8A8_rk3588.rkllm")
DEFAULT_IMAGE = os.path.join(DEMO_DIR, "demo.jpg")

FIXED_ARGS = [
    "2048", "4096", "3",
    "<|vision_start|>", "<|vision_end|>", "<|image_pad|>"
]

# ==================== 环境变量 ====================
def get_env():
    env = os.environ.copy()
    lib_path = os.path.join(DEMO_DIR, "lib")
    if os.path.exists(lib_path):
        env["LD_LIBRARY_PATH"] = lib_path + ":" + env.get("LD_LIBRARY_PATH", "")
    return env

# ==================== 核心调用函数 ====================
def call_model(image_path, user_prompt):
    cmd = [DEMO_PATH, image_path, RKNN_PATH, RKLLM_PATH] + FIXED_ARGS
    print("🔹 执行命令:", " ".join(cmd))

    proc = None
    try:
        proc = subprocess.Popen(
            cmd,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            cwd=DEMO_DIR,
            env=get_env(),
            text=True,
            encoding='utf-8',
            bufsize=1
        )

        # 发送用户输入（加换行）
        proc.stdin.write(user_prompt + "\n")
        proc.stdin.flush()
        # 关闭 stdin，但程序可能不会退出，所以我们不关闭，让它继续

        # 逐行读取，寻找 "robot:" 开头的行
        answer = None
        start_time = time.time()
        timeout = 30  # 总超时 30 秒

        while time.time() - start_time < timeout:
            # 使用 select 检查是否有输出
            import select
            rlist, _, _ = select.select([proc.stdout], [], [], 0.5)
            if rlist:
                line = proc.stdout.readline()
                if not line:
                    break
                line = line.strip()
                if "robot:" in line:
                    # 提取 robot: 后面的内容
                    parts = line.split("robot:", 1)
                    if len(parts) > 1:
                        answer = parts[1].strip()
                        print("📦 捕获回答:", answer)
                        break
            else:
                # 无数据，检查进程是否退出
                if proc.poll() is not None:
                    break
                # 如果已经过了 5 秒还没找到回答，但程序仍在运行，可能还没准备好，继续等
                continue

        # 如果没找到回答，尝试读取剩余输出
        if answer is None:
            # 读取所有剩余输出（最多再等 2 秒）
            time.sleep(2)
            remaining = proc.stdout.read()
            if remaining:
                # 尝试在其中寻找 robot:
                lines = remaining.splitlines()
                for line in lines:
                    if "robot:" in line:
                        parts = line.split("robot:", 1)
                        if len(parts) > 1:
                            answer = parts[1].strip()
                            break

        # 终止进程（如果还在运行）
        if proc.poll() is None:
            proc.terminate()
            proc.kill()

        return answer if answer else "(未获取到回答)"

    except Exception as e:
        if proc:
            proc.kill()
        return f"运行出错: {str(e)}"

# ==================== Streamlit 界面 ====================
st.set_page_config(page_title="Qwen2-VL 智能助手", layout="centered")
st.title("🤖 Qwen2-VL 多模态助手")

uploaded_file = st.file_uploader("上传图片（可选）", type=["jpg", "jpeg", "png"])
user_input = st.text_input("请输入你的问题：", placeholder="例如：描述这张图片里的内容")

if uploaded_file is not None:
    image = Image.open(uploaded_file)
    st.image(image, caption="已上传的图片", use_container_width=True)

if st.button("发送提问"):
    if not user_input:
        st.warning("请输入问题！")
        st.stop()

    if uploaded_file is not None:
        with tempfile.NamedTemporaryFile(delete=False, suffix=".jpg") as tmp:
            tmp.write(uploaded_file.getbuffer())
            tmp_image_path = tmp.name
        need_cleanup = True
    else:
        if os.path.exists(DEFAULT_IMAGE):
            tmp_image_path = DEFAULT_IMAGE
            need_cleanup = False
        else:
            st.error(f"默认图片不存在: {DEFAULT_IMAGE}")
            st.stop()

    with st.spinner("🧠 模型思考中..."):
        response = call_model(tmp_image_path, user_input)

    if need_cleanup and os.path.exists(tmp_image_path):
        os.unlink(tmp_image_path)

    st.success("💬 回答：")
    st.write(response)