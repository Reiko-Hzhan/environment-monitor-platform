package com.environment.backend.entity;

import com.baomidou.mybatisplus.annotation.IdType;
import com.baomidou.mybatisplus.annotation.TableId;
import com.baomidou.mybatisplus.annotation.TableName;
import lombok.Data;

import java.math.BigDecimal;
import java.util.Date;

@Data
@TableName("tb_threshold_rule")
public class ThresholdRule {
    @TableId(type = IdType.AUTO)
    private Long id;
    private String deviceId;
    private String sensorKey;
    private String operator;
    private BigDecimal thresholdValue;
    private String commandType;
    private String commandValue;
    private String targetBoard;
    private Boolean enabled;
    private Integer cooldownSeconds;
    private Date lastTriggeredAt;
    private Date createTime;
    private Date updateTime;
}

