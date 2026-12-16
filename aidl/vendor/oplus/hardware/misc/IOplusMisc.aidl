package vendor.oplus.hardware.misc;

@VintfStability
interface IOplusMisc {
    int initialize();
    int isMiscNodeSupport(int deviceId, int nodeFlag);
    String miscReadNodeFile(int deviceId, int nodeFlag);
    int miscWriteNodeFile(int deviceId, int nodeFlag, String info);
    boolean saveCalibrationData(int type, in byte[] calibrationData, int length);
}
