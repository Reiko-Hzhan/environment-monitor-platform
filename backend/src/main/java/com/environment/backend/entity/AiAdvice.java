package com.environment.backend.entity;

import com.baomidou.mybatisplus.annotation.*;
import lombok.Data;
import java.util.Date;

@Data
@TableName("tb_ai_advice")
public class AiAdvice {
    @TableId(type = IdType.AUTO)
    private Long id;
    private Long userId;
    private String deviceId;
    private String adviceText;
    @TableField(fill = FieldFill.INSERT)
    private Date createTime;
}