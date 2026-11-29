-- =====================================================
--  Hospital Management System - Database Schema
--  Run this file once in MySQL / MariaDB (XAMPP phpMyAdmin
--  ya command line:  mysql -u root -p < database.sql)
-- =====================================================

DROP DATABASE IF EXISTS hospital_db;
CREATE DATABASE hospital_db;
USE hospital_db;

-- -----------------------------------------------------
-- 1) DEPARTMENT
--    Pehle table bina primary key ke banaya,
--    phir ALTER TABLE ... ADD PRIMARY KEY se key lagayi
-- -----------------------------------------------------
CREATE TABLE department (
    dept_id   INT NOT NULL,
    dept_name VARCHAR(50) NOT NULL
);

ALTER TABLE department
    ADD PRIMARY KEY (dept_id);

-- -----------------------------------------------------
-- 2) DOCTOR  (foreign key -> department)
-- -----------------------------------------------------
CREATE TABLE doctor (
    doctor_id      INT AUTO_INCREMENT PRIMARY KEY,
    name           VARCHAR(50) NOT NULL,
    specialization VARCHAR(50),
    phone          VARCHAR(15),
    dept_id        INT,
    CONSTRAINT fk_doctor_dept
        FOREIGN KEY (dept_id) REFERENCES department(dept_id)
        ON DELETE SET NULL
);

-- -----------------------------------------------------
-- 3) PATIENT
--    'age' column baad me ALTER TABLE ... ADD COLUMN se add kiya
--    aur us par CHECK constraint lagaya
-- -----------------------------------------------------
CREATE TABLE patient (
    patient_id INT AUTO_INCREMENT PRIMARY KEY,
    name       VARCHAR(50) NOT NULL,
    gender     VARCHAR(10),
    phone      VARCHAR(15),
    address    VARCHAR(100)
);

ALTER TABLE patient
    ADD COLUMN age INT AFTER name;

ALTER TABLE patient
    ADD CONSTRAINT chk_patient_age CHECK (age >= 0 AND age <= 120);

-- -----------------------------------------------------
-- 4) APPOINTMENT  (patient aur doctor dono se link)
--    Foreign keys baad me ALTER TABLE ... ADD FOREIGN KEY se
-- -----------------------------------------------------
CREATE TABLE appointment (
    appointment_id INT AUTO_INCREMENT PRIMARY KEY,
    patient_id     INT NOT NULL,
    doctor_id      INT NOT NULL,
    appt_date      DATE NOT NULL,
    reason         VARCHAR(100),
    status         VARCHAR(20) DEFAULT 'Pending'
);

ALTER TABLE appointment
    ADD CONSTRAINT fk_appt_patient
    FOREIGN KEY (patient_id) REFERENCES patient(patient_id)
    ON DELETE CASCADE;

ALTER TABLE appointment
    ADD CONSTRAINT fk_appt_doctor
    FOREIGN KEY (doctor_id) REFERENCES doctor(doctor_id)
    ON DELETE CASCADE;

-- -----------------------------------------------------
-- SAMPLE DATA
-- -----------------------------------------------------
INSERT INTO department (dept_id, dept_name) VALUES
(1, 'Cardiology'),
(2, 'Neurology'),
(3, 'Orthopedics'),
(4, 'Pediatrics'),
(5, 'General Medicine');

INSERT INTO doctor (name, specialization, phone, dept_id) VALUES
('Dr. Ahmed Khan',   'Cardiologist',      '0300-1111111', 1),
('Dr. Sana Malik',   'Neurologist',       '0301-2222222', 2),
('Dr. Bilal Hussain','Orthopedic Surgeon','0302-3333333', 3),
('Dr. Ayesha Raza',  'Child Specialist',  '0303-4444444', 4),
('Dr. Usman Tariq',  'General Physician', '0304-5555555', 5);

INSERT INTO patient (name, age, gender, phone, address) VALUES
('Ali Raza',      35, 'Male',   '0311-1234567', 'G-9, Islamabad'),
('Fatima Noor',   28, 'Female', '0312-2345678', 'Saddar, Rawalpindi'),
('Hamza Sheikh',  52, 'Male',   '0313-3456789', 'F-10, Islamabad'),
('Zainab Iqbal',   8, 'Female', '0314-4567890', 'Bahria Town, Rawalpindi'),
('Usman Ghani',   45, 'Male',   '0315-5678901', 'I-8, Islamabad');

INSERT INTO appointment (patient_id, doctor_id, appt_date, reason, status) VALUES
(1, 1, '2026-12-01', 'Chest pain',        'Pending'),
(2, 2, '2026-12-01', 'Migraine',          'Pending'),
(3, 3, '2026-11-25', 'Knee pain',         'Completed'),
(4, 4, '2026-12-02', 'Fever',             'Pending'),
(5, 5, '2026-11-20', 'General checkup',   'Cancelled');
