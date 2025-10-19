#!/bin/bash

sudo firewall-cmd --zone=public --permanent --add-port=8083/tcp
sudo firewall-cmd --reload