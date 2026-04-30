import re
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
import matplotlib

# ==========================================
# 1. 设置中文字体 (防止 matplotlib 画图时中文乱码)
# ==========================================
# Windows 系统通常使用 SimHei，Mac 可以用 Arial Unicode MS
matplotlib.rcParams['font.sans-serif'] = ['SimHei', 'Arial Unicode MS']
matplotlib.rcParams['axes.unicode_minus'] = False # 正常显示负号

def parse_serial_log(file_path):
    """
    解析单片机串口输出的日志文本，并计算相对误差
    """
    data_list = []
    
    # 正则表达式匹配你的日志格式
    pattern = re.compile(
        r"\[(扫频试探|扫下限|扫上限)\]\s*"
        r"设定:F=(\d+)Hz,\s*D=([\d\.]+)%\s*->\s*"
        r"捕获:F=(\d+)Hz,\s*D=([\d\.]+)%\s*\|\s*"
        r"F差:([\d\.]+)\[[YN]\]\s*D差:([\d\.]+)\[[YN]\]\|\[(OK|XX)\]"
    )

    try:
        with open(file_path, 'r', encoding='utf-8') as f:
            for line in f:
                match = pattern.search(line)
                if match:
                    data_list.append({
                        'Type': match.group(1),
                        'Set_F': float(match.group(2)),
                        'Set_D': float(match.group(3)),
                        'Meas_F': float(match.group(4)),
                        'Meas_D': float(match.group(5)),
                        'Err_F': float(match.group(6)),  # 绝对误差 F
                        'Err_D': float(match.group(7)),  # 绝对误差 D
                        'Status': match.group(8)
                    })
    except FileNotFoundError:
        print(f"找不到文件: {file_path}，请确保日志文件和本脚本在同一目录下。")
        return pd.DataFrame()

    df = pd.DataFrame(data_list)
    
    # ==========================================
    # 数据增强：计算相对误差 (Relative Error)
    # ==========================================
    if not df.empty:
        df['Rel_Err_F'] = np.where(df['Set_F'] != 0, 
                                   (abs(df['Meas_F'] - df['Set_F']) / df['Set_F']) * 100, 
                                   0)
                                   
        df['Rel_Err_D'] = np.where(df['Set_D'] != 0, 
                                   (abs(df['Meas_D'] - df['Set_D']) / df['Set_D']) * 100, 
                                   0)

    return df

def plot_analysis(df):
    """
    绘制包含绝对误差和相对误差的双Y轴数据分析图表 (适配超高密度数据 + 连线趋势)
    """
    if df.empty:
        print("没有提取到有效数据，请检查日志格式是否匹配！")
        return

    # 分离三个阶段的数据，并排序以保证连线不会乱穿
    df_f_scan = df[df['Type'] == '扫频试探'].sort_values(by='Set_F', ascending=False)
    df_d_min = df[df['Type'] == '扫下限']
    df_d_max = df[df['Type'] == '扫上限']
    df_d_scan = pd.concat([df_d_min, df_d_max]).sort_values(by='Set_D')

    # ==========================================
    # 全局绘图参数优化
    # ==========================================
    pt_s = 8           # OK点的尺寸
    pt_err_s = 6       # XX点的尺寸
    pt_alpha = 0.6     # 散点半透明叠加效果
    line_alpha = 0.5   # 连线的透明度
    line_w = 1.5       # 连线粗细
    marker_ok = 'o'    # 圆点
    marker_xx = '.'    # 小微点代替原来的大红叉

    # ==========================================
    # 绘制图表 1：频率扫描的误差分析 (双Y轴同窗显示)
    # ==========================================
    if not df_f_scan.empty:
        fig, ax1 = plt.subplots(figsize=(12, 6))
        ok_points = df_f_scan[df_f_scan['Status'] == 'OK']
        xx_points = df_f_scan[df_f_scan['Status'] == 'XX']
        
        # 左侧 Y 轴：绘制绝对误差 (加粗连线 + 散点)
        ax1.plot(df_f_scan['Set_F'], df_f_scan['Err_F'], color='green', linestyle='-', linewidth=line_w, alpha=line_alpha, zorder=4)
        ax1.scatter(ok_points['Set_F'], ok_points['Err_F'], color='green', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='绝对误差 (OK)', zorder=5)
        ax1.scatter(xx_points['Set_F'], xx_points['Err_F'], color='red', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='绝对误差 (XX)', zorder=5)
        ax1.set_xlabel('设定频率 (Hz)')
        ax1.set_ylabel('绝对误差 |F_set - F_meas| (Hz)', color='green')
        ax1.tick_params(axis='y', labelcolor='green')
        ax1.invert_xaxis() # x轴反转 (高频往低频扫)
        ax1.grid(True, linestyle=':', alpha=0.5)

        # 右侧 Y 轴：绘制相对误差 (加粗连线 + 散点)
        ax2 = ax1.twinx()
        ax2.plot(df_f_scan['Set_F'], df_f_scan['Rel_Err_F'], color='blue', linestyle='-', linewidth=line_w, alpha=line_alpha, zorder=4)
        ax2.scatter(ok_points['Set_F'], ok_points['Rel_Err_F'], color='blue', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='相对误差 (OK)', zorder=5)
        ax2.scatter(xx_points['Set_F'], xx_points['Rel_Err_F'], color='purple', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='相对误差 (XX)', zorder=5)
        ax2.set_ylabel('相对误差 (%)', color='blue')
        ax2.tick_params(axis='y', labelcolor='blue')

        lines_1, labels_1 = ax1.get_legend_handles_labels()
        lines_2, labels_2 = ax2.get_legend_handles_labels()
        ax1.legend(lines_1 + lines_2, labels_1 + labels_2, loc='upper left', markerscale=2)

        plt.title('图1：频率扫描阶段 - 绝对与相对误差趋势分析 (双Y轴)')
        plt.tight_layout()
        plt.savefig('Plot_1_Freq_Scan_Error.png', dpi=300)
        print("已自动保存 -> Plot_1_Freq_Scan_Error.png")

    # ==========================================
    # 绘制图表 2：占空比扫描的 占空比 误差分析 (1x2 布局)
    # ==========================================
    if not df_d_scan.empty:
        fig, (ax_lin, ax_err1) = plt.subplots(1, 2, figsize=(16, 6))
        
        ok_points_d = df_d_scan[df_d_scan['Status'] == 'OK']
        xx_points_d = df_d_scan[df_d_scan['Status'] == 'XX']

        # 子图 2.1: 设定占空比 vs 实测占空比 (带趋势连线)
        ax_lin.plot(df_d_scan['Set_D'], df_d_scan['Meas_D'], color='blue', linestyle='-', linewidth=1.0, alpha=0.3, zorder=4)
        ax_lin.scatter(ok_points_d['Set_D'], ok_points_d['Meas_D'], color='blue', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='有效捕获 (OK)', zorder=5)
        ax_lin.scatter(xx_points_d['Set_D'], xx_points_d['Meas_D'], color='red', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='无效/超差 (XX)', zorder=5)
        ax_lin.plot([0, 100], [0, 100], color='gray', linestyle='--', linewidth=1.5, label='理想线性(y=x)', zorder=3)
        ax_lin.set_title('占空比输入-输出线性度分析')
        ax_lin.set_xlabel('设定占空比 (%)')
        ax_lin.set_ylabel('实测占空比 (%)')
        ax_lin.legend(loc='upper left', markerscale=3)
        ax_lin.grid(True, linestyle=':', alpha=0.5)

        # 子图 2.2: 占空比误差同窗对比 (带趋势连线)
        ax_err1.plot(df_d_scan['Set_D'], df_d_scan['Err_D'], color='green', linestyle='-', linewidth=line_w, alpha=line_alpha, zorder=4)
        ax_err1.scatter(ok_points_d['Set_D'], ok_points_d['Err_D'], color='green', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='D 绝对误差 (OK)', zorder=5)
        ax_err1.scatter(xx_points_d['Set_D'], xx_points_d['Err_D'], color='red', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='D 绝对误差 (XX)', zorder=5)
        ax_err1.set_xlabel('设定占空比 (%)')
        ax_err1.set_ylabel('占空比绝对误差 (%)', color='green')
        ax_err1.tick_params(axis='y', labelcolor='green')
        ax_err1.grid(True, linestyle=':', alpha=0.5)

        ax_err2 = ax_err1.twinx()
        ax_err2.plot(df_d_scan['Set_D'], df_d_scan['Rel_Err_D'], color='blue', linestyle='-', linewidth=line_w, alpha=line_alpha, zorder=4)
        ax_err2.scatter(ok_points_d['Set_D'], ok_points_d['Rel_Err_D'], color='blue', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='D 相对误差 (OK)', zorder=5)
        ax_err2.scatter(xx_points_d['Set_D'], xx_points_d['Rel_Err_D'], color='purple', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='D 相对误差 (XX)', zorder=5)
        ax_err2.set_ylabel('占空比相对误差 (%)', color='blue')
        ax_err2.tick_params(axis='y', labelcolor='blue')

        lines_1, labels_1 = ax_err1.get_legend_handles_labels()
        lines_2, labels_2 = ax_err2.get_legend_handles_labels()
        ax_err1.legend(lines_1 + lines_2, labels_1 + labels_2, loc='upper center', markerscale=3)
        ax_err1.set_title('占空比扫描阶段 - 占空比误差趋势 (双Y轴)')

        plt.tight_layout()
        plt.savefig('Plot_2_Duty_Scan_Analysis.png', dpi=300)
        print("已自动保存 -> Plot_2_Duty_Scan_Analysis.png")

    # ==========================================
    # 绘制图表 3：占空比扫描过程中的 频率稳定性分析 (带趋势连线)
    # ==========================================
    if not df_d_scan.empty:
        fig, ax3 = plt.subplots(figsize=(12, 6))
        
        fixed_freq = int(df_d_scan['Set_F'].iloc[0])

        ax3.plot(df_d_scan['Set_D'], df_d_scan['Err_F'], color='green', linestyle='-', linewidth=line_w, alpha=line_alpha, zorder=4)
        ax3.scatter(ok_points_d['Set_D'], ok_points_d['Err_F'], color='green', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='频率绝对误差 (OK)', zorder=5)
        ax3.scatter(xx_points_d['Set_D'], xx_points_d['Err_F'], color='red', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='频率绝对误差 (XX)', zorder=5)
        ax3.set_xlabel('设定占空比 (%)')
        ax3.set_ylabel('频率绝对误差 |F_set - F_meas| (Hz)', color='green')
        ax3.tick_params(axis='y', labelcolor='green')
        ax3.grid(True, linestyle=':', alpha=0.5)

        ax4 = ax3.twinx()
        ax4.plot(df_d_scan['Set_D'], df_d_scan['Rel_Err_F'], color='blue', linestyle='-', linewidth=line_w, alpha=line_alpha, zorder=4)
        ax4.scatter(ok_points_d['Set_D'], ok_points_d['Rel_Err_F'], color='blue', marker=marker_ok, s=pt_s, alpha=pt_alpha, label='频率相对误差 (OK)', zorder=5)
        ax4.scatter(xx_points_d['Set_D'], xx_points_d['Rel_Err_F'], color='purple', marker=marker_xx, s=pt_err_s, alpha=pt_alpha, label='频率相对误差 (XX)', zorder=5)
        ax4.set_ylabel('频率相对误差 (%)', color='blue')
        ax4.tick_params(axis='y', labelcolor='blue')

        lines_3, labels_3 = ax3.get_legend_handles_labels()
        lines_4, labels_4 = ax4.get_legend_handles_labels()
        ax3.legend(lines_3 + lines_4, labels_3 + labels_4, loc='upper center', bbox_to_anchor=(0.5, -0.15), ncol=2, markerscale=3)

        plt.title(f'图3：占空比扫描阶段 - 频率稳定性分析 (固定基准频率: {fixed_freq} Hz)')
        plt.tight_layout()
        plt.savefig('Plot_3_Duty_Scan_Freq_Stability.png', dpi=300, bbox_inches='tight')
        print("已自动保存 -> Plot_3_Duty_Scan_Freq_Stability.png")

if __name__ == "__main__":
    log_file = "serial_log.txt"
    print(f"正在分析日志文件: {log_file} ...")
    
    df_log = parse_serial_log(log_file)
    plot_analysis(df_log)
    
    if not df_log.empty:
        print("\n✅ 数据分析完成！高清截图已保存到当前文件夹。")
        print("💡 正在打开交互式图像界面...")
        print("  - 你可以使用窗口左下角的【放大镜】和【十字箭头】工具随意放大查看局部细节。")
        print("  - 关闭所有弹出的图像窗口后，本脚本才会完全退出。")
        
        # 激活 Matplotlib 的交互式图形界面 (GUI)
        plt.show()