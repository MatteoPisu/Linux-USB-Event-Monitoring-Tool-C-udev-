#include <stdio.h>
#include <stdlib.h>
#include <libudev.h>
#include <unistd.h>
#include <sys/select.h>

struct udev* init_udev();
struct udev_monitor* init_monitor(struct udev* udev);
void event_loop(struct udev_monitor* mon);
void cleanup(struct udev* udev, struct udev_monitor* mon);


int main(){
        struct udev* udev = init_udev();
    if (!udev) return 1;

    struct udev_monitor* mon = init_monitor(udev);
    if (!mon) {
        cleanup(udev, NULL);  
        return 1;
    }

    event_loop(mon); 

    cleanup(udev, mon); 
    return 0;

}

struct udev* init_udev(){
    struct udev* udev = udev_new();
    if (udev == NULL){
        fprintf(stderr, "Failed to create udev\n");
        return NULL;
    }
    return udev;
}
struct udev_monitor* init_monitor(struct udev* udev){
    struct udev_monitor* mon = udev_monitor_new_from_netlink(udev, "udev");
    if (!mon) {
    fprintf(stderr, "Error: Failed to create udev monitor.\n");
    return NULL;
    }
        if (udev_monitor_filter_add_match_subsystem_devtype(mon, "usb", NULL) < 0) {
        fprintf(stderr, "Error: Failed to set USB filter.\n");
        udev_monitor_unref(mon);
        return NULL;
    }

    if (udev_monitor_enable_receiving(mon) < 0) {
        fprintf(stderr, "Error: Failed to enable udev monitor receiving.\n");
        udev_monitor_unref(mon);
        return NULL;
    }

    return mon;
}
void event_loop(struct udev_monitor* mon){
    int fd = udev_monitor_get_fd(mon);
    
    while(1){
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(fd, &fds);

        int ret = select(fd + 1, &fds, NULL, NULL, NULL);
        if(ret < 0){
            perror("select");
            break;
        }

        struct udev_device* dev = udev_monitor_receive_device(mon);
        if (!dev){
            fprintf(stderr, "No device received\n");
            continue;
        }

        const char *action = udev_device_get_action(dev);
        printf("Action: %s\n", action ? action : "N/A");

        const char *vendor = udev_device_get_sysattr_value(dev, "idVendor");
        const char *product = udev_device_get_sysattr_value(dev, "idProduct");
        const char *serial = udev_device_get_sysattr_value(dev, "serial");
        const char *devnode = udev_device_get_devnode(dev);

        printf("Vendor ID: %s\n", vendor ? vendor : "N/A");
        printf("Product ID: %s\n", product ? product : "N/A");
        printf("Serial: %s\n", serial ? serial : "N/A");
        printf("Device path: %s\n", devnode ? devnode : "N/A");
        printf("-----------------------------\n");

        udev_device_unref(dev);
    }
}
    void cleanup(struct udev* udev, struct udev_monitor* mon) {
    if (mon) {
        udev_monitor_unref(mon);
        printf("Monitor cleaned up.\n");
    }
    if (udev) {
        udev_unref(udev);
        printf("Udev context cleaned up.\n");
    }
}