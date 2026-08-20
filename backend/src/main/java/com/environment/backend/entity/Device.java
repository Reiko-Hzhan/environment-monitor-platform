package com.environment.backend.entity;

import com.baomidou.mybatisplus.annotation.*;
import lombok.Data;
import java.util.Date;

@Data
@TableName("tb_device")
public class Device {
    @TableId(type = IdType.AUTO)
    private Long id;
    private String deviceId;          // 后端生成的唯一ID
    private String deviceName;
    private Long userId;
    private Integer modelId;
    private String description;
    private Integer batteryLevel;      // 设备电量（0-100，可空）
    private String sensors;            // JSON字符串，如 ["temperature","humidity"]
    private String actuators;          // JSON字符串，如 ["light","fan"]
    private Integer status;             // 0离线 1在线
    private Boolean isActive;
    private Date activationTime;
    private Date lastSeen;
    @TableField(fill = FieldFill.INSERT)
    private Date createTime;
    @TableField(fill = FieldFill.INSERT_UPDATE)
    private Date updateTime;
}