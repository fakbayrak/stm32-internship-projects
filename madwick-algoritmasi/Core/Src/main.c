#define ACC_SENSITIVITY   16384.0f
#define GYRO_SENSITIVITY  131.0f
#define DEG_TO_RAD        0.0174532925f
#define RAD_TO_DEG        57.2957795f

float q0 = 1.0f, q1 = 0.0f, q2 = 0.0f, q3 = 0.0f;
float beta = 0.1f;
float imu_dT = 0.02f;

void Madgwick_Update(float ax, float ay, float az, float gx, float gy, float gz)
{
    float recipNorm;
    float qDot1, qDot2, qDot3, qDot4;

    // Gyro contribution
    qDot1 = 0.5f * (-q1 * gx - q2 * gy - q3 * gz);
    qDot2 = 0.5f * ( q0 * gx + q2 * gz - q3 * gy);
    qDot3 = 0.5f * ( q0 * gy - q1 * gz + q3 * gx);
    qDot4 = 0.5f * ( q0 * gz + q1 * gy - q2 * gx);

    // Accelerometer valid ise düzeltme uygula
    if (!((ax == 0.0f) && (ay == 0.0f) && (az == 0.0f)))
    {
        float norm = sqrtf(ax * ax + ay * ay + az * az);
        if (norm > 0.0f)
        {
            ax /= norm;
            ay /= norm;
            az /= norm;

            float _2q0 = 2.0f * q0;
            float _2q1 = 2.0f * q1;
            float _2q2 = 2.0f * q2;
            float _2q3 = 2.0f * q3;
            float _4q0 = 4.0f * q0;
            float _4q1 = 4.0f * q1;
            float _4q2 = 4.0f * q2;
            float _8q1 = 8.0f * q1;
            float _8q2 = 8.0f * q2;
            float q0q0 = q0 * q0;
            float q1q1 = q1 * q1;
            float q2q2 = q2 * q2;
            float q3q3 = q3 * q3;

            float s0 = _4q0 * q2q2 + _2q2 * ax + _4q0 * q1q1 - _2q1 * ay;
            float s1 = _4q1 * q3q3 - _2q3 * ax + 4.0f * q0q0 * q1 - _2q0 * ay
                     - _4q1 + _8q1 * q1q1 + _8q1 * q2q2 + _4q1 * az;
            float s2 = 4.0f * q0q0 * q2 + _2q0 * ax + _4q2 * q3q3 - _2q3 * ay
                     - _4q2 + _8q2 * q1q1 + _8q2 * q2q2 + _4q2 * az;
            float s3 = 4.0f * q1q1 * q3 - _2q1 * ax + 4.0f * q2q2 * q3 - _2q2 * ay;

            norm = sqrtf(s0 * s0 + s1 * s1 + s2 * s2 + s3 * s3);
            if (norm > 0.0f)
            {
                recipNorm = 1.0f / norm;
                s0 *= recipNorm;
                s1 *= recipNorm;
                s2 *= recipNorm;
                s3 *= recipNorm;

                qDot1 -= beta * s0;
                qDot2 -= beta * s1;
                qDot3 -= beta * s2;
                qDot4 -= beta * s3;
            }
        }
    }

    // Integrate
    q0 += qDot1 * imu_dT;
    q1 += qDot2 * imu_dT;
    q2 += qDot3 * imu_dT;
    q3 += qDot4 * imu_dT;

    // Quaternion normalize
    float norm = sqrtf(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    if (norm > 0.0f)
    {
        recipNorm = 1.0f / norm;
        q0 *= recipNorm;
        q1 *= recipNorm;
        q2 *= recipNorm;
        q3 *= recipNorm;
    }
}

void Quaternion_To_Euler(float *roll, float *pitch)
{
    float sinp;

    *roll = atan2f(2.0f * (q0 * q1 + q2 * q3),
                   1.0f - 2.0f * (q1 * q1 + q2 * q2)) * RAD_TO_DEG;

    sinp = 2.0f * (q0 * q2 - q3 * q1);
    if (sinp > 1.0f)  sinp = 1.0f;
    if (sinp < -1.0f) sinp = -1.0f;

    *pitch = asinf(sinp) * RAD_TO_DEG;
}
