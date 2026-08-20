-- ======================================================
-- Database bootstrap script for environment_monitor
-- Charset: utf8mb4 / Collation: utf8mb4_0900_ai_ci
-- Purpose: full initialization for a fresh database
-- ======================================================

CREATE DATABASE IF NOT EXISTS `environment_monitor`
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_0900_ai_ci;

USE `environment_monitor`;

-- ======================================================
-- 1. 用户表（tb_user）
-- ======================================================
CREATE TABLE IF NOT EXISTS `tb_user` (
  `id` BIGINT AUTO_INCREMENT PRIMARY KEY COMMENT '主键ID',
  `username` VARCHAR(50) NOT NULL COMMENT '登录账号',
  `password` VARCHAR(100) NOT NULL COMMENT '密码（MD5加密）',
  `nickname` VARCHAR(100) DEFAULT NULL COMMENT '昵称',
  `email` VARCHAR(100) DEFAULT NULL COMMENT '邮箱',
  `phone` VARCHAR(20) DEFAULT NULL COMMENT '手机号',
  `create_time` DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  `update_time` DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
  UNIQUE KEY `uk_username` (`username`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='用户表';

-- ======================================================
-- 2. 设备表（tb_device）
-- ======================================================
CREATE TABLE IF NOT EXISTS `tb_device` (
  `id` BIGINT AUTO_INCREMENT PRIMARY KEY COMMENT '主键ID',
  `device_id` VARCHAR(50) NOT NULL COMMENT '设备唯一标识',
  `device_name` VARCHAR(100) NOT NULL COMMENT '用户自定义的设备名称',
  `user_id` BIGINT DEFAULT NULL COMMENT '绑定用户ID（NULL表示未绑定）',
  `model_id` INT DEFAULT NULL COMMENT '型号ID（预留字段）',
  `description` VARCHAR(500) DEFAULT NULL COMMENT '设备描述',
  `battery_level` TINYINT UNSIGNED DEFAULT NULL COMMENT '设备电量百分比（0-100，可空）',
  `sensors` JSON NOT NULL COMMENT '支持的传感器数组，如["temperature","humidity","co2"]',
  `actuators` JSON DEFAULT NULL COMMENT '支持的执行器数组，如["light","fan","pump","heater","humidifier","alarm","backup_1"]',
  `status` TINYINT NOT NULL DEFAULT 0 COMMENT '设备状态：0离线 1在线',
  `is_active` TINYINT NOT NULL DEFAULT 0 COMMENT '是否已激活（物理设备首次连接后置为1）',
  `activation_time` DATETIME DEFAULT NULL COMMENT '激活时间',
  `last_seen` DATETIME DEFAULT NULL COMMENT '最后在线时间',
  `create_time` DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '记录创建时间',
  `update_time` DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '记录更新时间',
  UNIQUE KEY `uk_device_id` (`device_id`),
  KEY `idx_user_id` (`user_id`),
  KEY `idx_status` (`status`),
  KEY `idx_device_user` (`device_id`, `user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='设备表';

-- ======================================================
-- 3. 环境参数记录表（tb_environment_data）
-- ======================================================
CREATE TABLE IF NOT EXISTS `tb_environment_data` (
  `id` BIGINT AUTO_INCREMENT PRIMARY KEY COMMENT '主键ID',
  `device_id` VARCHAR(50) NOT NULL COMMENT '设备ID',
  `air_temperature` DECIMAL(5,2) DEFAULT NULL COMMENT '空气温度(℃)',
  `air_humidity` DECIMAL(5,2) DEFAULT NULL COMMENT '空气湿度(%RH)',
  `co2` INT DEFAULT NULL COMMENT '二氧化碳浓度(ppm)',
  `air_quality` INT DEFAULT NULL COMMENT '空气质量指数（0-500）',
  `light_intensity` DECIMAL(8,2) DEFAULT NULL COMMENT '光照强度(lux)',
  `smoke` DECIMAL(8,2) DEFAULT NULL COMMENT '烟雾浓度(ppm)',
  `flame` TINYINT DEFAULT NULL COMMENT '火焰检测：0无火焰 1有火焰',
  `soil_temperature` DECIMAL(5,2) DEFAULT NULL COMMENT '土壤温度(℃)',
  `soil_humidity` DECIMAL(5,2) DEFAULT NULL COMMENT '土壤湿度(%)',
  `soil_ph` DECIMAL(3,2) DEFAULT NULL COMMENT '土壤pH值',
  `soil_nitrogen` DECIMAL(8,2) DEFAULT NULL COMMENT '土壤氮含量(mg/kg)',
  `soil_phosphorus` DECIMAL(8,2) DEFAULT NULL COMMENT '土壤磷含量(mg/kg)',
  `soil_potassium` DECIMAL(8,2) DEFAULT NULL COMMENT '土壤钾含量(mg/kg)',
  `collect_time` DATETIME NOT NULL COMMENT '设备采集时间',
  `create_time` DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '写入数据库的时间',
  KEY `idx_device_id` (`device_id`),
  KEY `idx_collect_time` (`collect_time`),
  KEY `idx_device_collect` (`device_id`, `collect_time` DESC)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='环境参数记录表';

-- ======================================================
-- 4. 命令记录表（tb_command）
-- ======================================================
CREATE TABLE IF NOT EXISTS `tb_command` (
  `id` BIGINT AUTO_INCREMENT PRIMARY KEY COMMENT '主键ID',
  `device_id` VARCHAR(50) NOT NULL COMMENT '目标设备ID',
  `command_type` VARCHAR(20) NOT NULL COMMENT '命令类型，如light/fan/pump/heater/humidifier/alarm/buzzer/backup_1',
  `command_value` VARCHAR(50) DEFAULT NULL COMMENT '命令值，如on/off或具体参数',
  `source` VARCHAR(20) NOT NULL DEFAULT 'manual' COMMENT '命令来源：manual / ai / rule',
  `advice_id` BIGINT DEFAULT NULL COMMENT '关联AI建议ID',
  `status` TINYINT NOT NULL DEFAULT 0 COMMENT '命令状态：0待发送 1已发送 2执行成功 3执行失败',
  `send_time` DATETIME DEFAULT NULL COMMENT '发送时间',
  `execute_time` DATETIME DEFAULT NULL COMMENT '执行完成时间',
  `result_message` VARCHAR(255) DEFAULT NULL COMMENT '执行结果描述',
  `create_time` DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '命令创建时间',
  KEY `idx_device_id` (`device_id`),
  KEY `idx_status` (`status`),
  KEY `idx_source` (`source`),
  KEY `idx_advice_id` (`advice_id`),
  KEY `idx_device_create_time` (`device_id`, `create_time`),
  KEY `idx_device_status` (`device_id`, `status`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='命令记录表';

-- ======================================================
-- 5. AI建议表（tb_ai_advice）
-- ======================================================
CREATE TABLE IF NOT EXISTS `tb_ai_advice` (
  `id` BIGINT AUTO_INCREMENT PRIMARY KEY COMMENT '主键ID',
  `user_id` BIGINT NOT NULL COMMENT '用户ID',
  `device_id` VARCHAR(50) DEFAULT NULL COMMENT '关联设备ID',
  `advice_text` TEXT NOT NULL COMMENT 'AI生成的建议内容',
  `create_time` DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '建议生成时间',
  KEY `idx_user_id` (`user_id`),
  KEY `idx_device_id` (`device_id`),
  KEY `idx_user_device_create_time` (`user_id`, `device_id`, `create_time`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='AI建议表';

-- ======================================================
-- 6. 阈值控制规则表（tb_threshold_rule）
-- ======================================================
CREATE TABLE IF NOT EXISTS `tb_threshold_rule` (
  `id` BIGINT AUTO_INCREMENT PRIMARY KEY COMMENT '主键ID',
  `device_id` VARCHAR(50) NOT NULL COMMENT '设备ID',
  `sensor_key` VARCHAR(50) NOT NULL COMMENT '传感器字段，如air_temperature',
  `operator` VARCHAR(10) NOT NULL COMMENT '比较符：gt/gte/lt/lte',
  `threshold_value` DECIMAL(10,2) NOT NULL COMMENT '阈值',
  `command_type` VARCHAR(20) NOT NULL COMMENT '执行器类型，如fan/pump/light/heater/humidifier/alarm/buzzer/backup_1',
  `command_value` VARCHAR(50) DEFAULT NULL COMMENT '命令值，如ON/OFF',
  `target_board` VARCHAR(20) NOT NULL DEFAULT 'control' COMMENT '目标板卡：control/display/collector',
  `enabled` TINYINT(1) NOT NULL DEFAULT 1 COMMENT '是否启用',
  `cooldown_seconds` INT NOT NULL DEFAULT 0 COMMENT '触发冷却时间（秒）',
  `last_triggered_at` DATETIME DEFAULT NULL COMMENT '上次触发时间',
  `create_time` DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  `update_time` DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
  KEY `idx_device_id` (`device_id`),
  KEY `idx_device_enabled` (`device_id`, `enabled`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='设备阈值控制规则表';

