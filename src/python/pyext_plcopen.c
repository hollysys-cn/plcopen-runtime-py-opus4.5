/**
 * @file pyext_plcopen.c
 * @brief Python C扩展模块 - 暴露PLCOpen功能块给Python
 */

#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "structmember.h"

#include "plcopen_types.h"
#include "function_block.h"
#include "block_registry.h"
#include "pid.h"
#include "pt1.h"

/*******************************************************************************
 * PID Python对象
 ******************************************************************************/

typedef struct {
    PyObject_HEAD
    PID_State* state;
} PyPID;

static void PyPID_dealloc(PyPID* self) {
    if (self->state != NULL) {
        pid_destroy(self->state);
        free(self->state);
        self->state = NULL;
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyObject* PyPID_new(PyTypeObject* type, PyObject* args, PyObject* kwds) {
    PyPID* self = (PyPID*)type->tp_alloc(type, 0);
    if (self != NULL) {
        self->state = NULL;
    }
    return (PyObject*)self;
}

static int PyPID_init(PyPID* self, PyObject* args, PyObject* kwds) {
    static char* kwlist[] = {"Kp", "Ki", "Kd", "out_min", "out_max", NULL};
    double Kp = 1.0, Ki = 0.0, Kd = 0.0;
    double out_min = -1000.0, out_max = 1000.0;
    
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "|ddddd", kwlist,
                                      &Kp, &Ki, &Kd, &out_min, &out_max)) {
        return -1;
    }
    
    self->state = (PID_State*)malloc(sizeof(PID_State));
    if (self->state == NULL) {
        PyErr_SetString(PyExc_MemoryError, "Failed to allocate PID state");
        return -1;
    }
    
    memset(self->state, 0, sizeof(PID_State));
    fb_header_init(&self->state->header, FB_TYPE_PID, "PyPID", pid_get_vtable());
    pid_init(self->state);
    
    self->state->Kp = Kp;
    self->state->Ki = Ki;
    self->state->Kd = Kd;
    self->state->out_min = out_min;
    self->state->out_max = out_max;
    
    return 0;
}

static PyObject* PyPID_execute(PyPID* self, PyObject* args, PyObject* kwds) {
    static char* kwlist[] = {"pv", "dt", NULL};
    double pv, dt;
    
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &pv, &dt)) {
        return NULL;
    }
    
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return NULL;
    }
    
    self->state->pv = pv;
    int result = pid_execute(self->state, dt);
    
    if (result != PLCOPEN_OK) {
        PyErr_SetString(PyExc_RuntimeError, "PID execution failed");
        return NULL;
    }
    
    return PyFloat_FromDouble(self->state->output);
}

static PyObject* PyPID_reset(PyPID* self, PyObject* Py_UNUSED(ignored)) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return NULL;
    }
    
    pid_reset(self->state);
    Py_RETURN_NONE;
}

/* Getter/Setter for setpoint */
static PyObject* PyPID_get_setpoint(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->setpoint);
}

static int PyPID_set_setpoint(PyPID* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return -1;
    }
    if (!PyFloat_Check(value) && !PyLong_Check(value)) {
        PyErr_SetString(PyExc_TypeError, "setpoint must be a number");
        return -1;
    }
    self->state->setpoint = PyFloat_AsDouble(value);
    return 0;
}

/* Getter/Setter for output (read-only) */
static PyObject* PyPID_get_output(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->output);
}

/* Getter/Setter for error (read-only) */
static PyObject* PyPID_get_error(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->error);
}

/* Getter/Setter for Kp */
static PyObject* PyPID_get_Kp(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->Kp);
}

static int PyPID_set_Kp(PyPID* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return -1;
    }
    self->state->Kp = PyFloat_AsDouble(value);
    return 0;
}

/* Getter/Setter for Ki */
static PyObject* PyPID_get_Ki(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->Ki);
}

static int PyPID_set_Ki(PyPID* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return -1;
    }
    self->state->Ki = PyFloat_AsDouble(value);
    return 0;
}

/* Getter/Setter for Kd */
static PyObject* PyPID_get_Kd(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->Kd);
}

static int PyPID_set_Kd(PyPID* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return -1;
    }
    self->state->Kd = PyFloat_AsDouble(value);
    return 0;
}

/* Getter/Setter for out_min */
static PyObject* PyPID_get_out_min(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->out_min);
}

static int PyPID_set_out_min(PyPID* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return -1;
    }
    self->state->out_min = PyFloat_AsDouble(value);
    return 0;
}

/* Getter/Setter for out_max */
static PyObject* PyPID_get_out_max(PyPID* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->out_max);
}

static int PyPID_set_out_max(PyPID* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PID not initialized");
        return -1;
    }
    self->state->out_max = PyFloat_AsDouble(value);
    return 0;
}

static PyGetSetDef PyPID_getsetters[] = {
    {"setpoint", (getter)PyPID_get_setpoint, (setter)PyPID_set_setpoint, "Setpoint value", NULL},
    {"output", (getter)PyPID_get_output, NULL, "Control output (read-only)", NULL},
    {"error", (getter)PyPID_get_error, NULL, "Current error (read-only)", NULL},
    {"Kp", (getter)PyPID_get_Kp, (setter)PyPID_set_Kp, "Proportional gain", NULL},
    {"Ki", (getter)PyPID_get_Ki, (setter)PyPID_set_Ki, "Integral gain", NULL},
    {"Kd", (getter)PyPID_get_Kd, (setter)PyPID_set_Kd, "Derivative gain", NULL},
    {"out_min", (getter)PyPID_get_out_min, (setter)PyPID_set_out_min, "Output minimum limit", NULL},
    {"out_max", (getter)PyPID_get_out_max, (setter)PyPID_set_out_max, "Output maximum limit", NULL},
    {NULL}
};

static PyMethodDef PyPID_methods[] = {
    {"execute", (PyCFunction)PyPID_execute, METH_VARARGS | METH_KEYWORDS,
     "Execute PID calculation. Args: pv (process variable), dt (time step in seconds)"},
    {"reset", (PyCFunction)PyPID_reset, METH_NOARGS,
     "Reset PID state"},
    {NULL}
};

static PyTypeObject PyPIDType = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name = "plcopen.PID",
    .tp_doc = "PID Controller Function Block",
    .tp_basicsize = sizeof(PyPID),
    .tp_itemsize = 0,
    .tp_flags = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_new = PyPID_new,
    .tp_init = (initproc)PyPID_init,
    .tp_dealloc = (destructor)PyPID_dealloc,
    .tp_methods = PyPID_methods,
    .tp_getset = PyPID_getsetters,
};

/*******************************************************************************
 * PT1 Python对象
 ******************************************************************************/

typedef struct {
    PyObject_HEAD
    PT1_State* state;
} PyPT1;

static void PyPT1_dealloc(PyPT1* self) {
    if (self->state != NULL) {
        pt1_destroy(self->state);
        free(self->state);
        self->state = NULL;
    }
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyObject* PyPT1_new(PyTypeObject* type, PyObject* args, PyObject* kwds) {
    PyPT1* self = (PyPT1*)type->tp_alloc(type, 0);
    if (self != NULL) {
        self->state = NULL;
    }
    return (PyObject*)self;
}

static int PyPT1_init(PyPT1* self, PyObject* args, PyObject* kwds) {
    static char* kwlist[] = {"gain", "time_constant", NULL};
    double gain = 1.0, time_constant = 1.0;
    
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "|dd", kwlist,
                                      &gain, &time_constant)) {
        return -1;
    }
    
    self->state = (PT1_State*)malloc(sizeof(PT1_State));
    if (self->state == NULL) {
        PyErr_SetString(PyExc_MemoryError, "Failed to allocate PT1 state");
        return -1;
    }
    
    memset(self->state, 0, sizeof(PT1_State));
    fb_header_init(&self->state->header, FB_TYPE_PT1, "PyPT1", pt1_get_vtable());
    pt1_init(self->state);
    
    self->state->gain = gain;
    self->state->time_constant = time_constant;
    
    return 0;
}

static PyObject* PyPT1_execute(PyPT1* self, PyObject* args, PyObject* kwds) {
    static char* kwlist[] = {"input", "dt", NULL};
    double input, dt;
    
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &input, &dt)) {
        return NULL;
    }
    
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PT1 not initialized");
        return NULL;
    }
    
    self->state->input = input;
    int result = pt1_execute(self->state, dt);
    
    if (result != PLCOPEN_OK) {
        PyErr_SetString(PyExc_RuntimeError, "PT1 execution failed");
        return NULL;
    }
    
    return PyFloat_FromDouble(self->state->output);
}

static PyObject* PyPT1_reset(PyPT1* self, PyObject* Py_UNUSED(ignored)) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PT1 not initialized");
        return NULL;
    }
    
    pt1_reset(self->state);
    Py_RETURN_NONE;
}

/* Getter/Setter for gain */
static PyObject* PyPT1_get_gain(PyPT1* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->gain);
}

static int PyPT1_set_gain(PyPT1* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PT1 not initialized");
        return -1;
    }
    self->state->gain = PyFloat_AsDouble(value);
    return 0;
}

/* Getter/Setter for time_constant */
static PyObject* PyPT1_get_time_constant(PyPT1* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->time_constant);
}

static int PyPT1_set_time_constant(PyPT1* self, PyObject* value, void* closure) {
    if (self->state == NULL) {
        PyErr_SetString(PyExc_RuntimeError, "PT1 not initialized");
        return -1;
    }
    self->state->time_constant = PyFloat_AsDouble(value);
    return 0;
}

/* Getter for output (read-only) */
static PyObject* PyPT1_get_output(PyPT1* self, void* closure) {
    if (self->state == NULL) Py_RETURN_NONE;
    return PyFloat_FromDouble(self->state->output);
}

static PyGetSetDef PyPT1_getsetters[] = {
    {"gain", (getter)PyPT1_get_gain, (setter)PyPT1_set_gain, "Gain K", NULL},
    {"time_constant", (getter)PyPT1_get_time_constant, (setter)PyPT1_set_time_constant, "Time constant T (seconds)", NULL},
    {"output", (getter)PyPT1_get_output, NULL, "Output (read-only)", NULL},
    {NULL}
};

static PyMethodDef PyPT1_methods[] = {
    {"execute", (PyCFunction)PyPT1_execute, METH_VARARGS | METH_KEYWORDS,
     "Execute PT1 calculation. Args: input (input signal), dt (time step in seconds)"},
    {"reset", (PyCFunction)PyPT1_reset, METH_NOARGS,
     "Reset PT1 state"},
    {NULL}
};

static PyTypeObject PyPT1Type = {
    PyVarObject_HEAD_INIT(NULL, 0)
    .tp_name = "plcopen.PT1",
    .tp_doc = "First-Order Lag (PT1) Function Block",
    .tp_basicsize = sizeof(PyPT1),
    .tp_itemsize = 0,
    .tp_flags = Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE,
    .tp_new = PyPT1_new,
    .tp_init = (initproc)PyPT1_init,
    .tp_dealloc = (destructor)PyPT1_dealloc,
    .tp_methods = PyPT1_methods,
    .tp_getset = PyPT1_getsetters,
};

/*******************************************************************************
 * 模块定义
 ******************************************************************************/

static PyMethodDef plcopen_methods[] = {
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef plcopenmodule = {
    PyModuleDef_HEAD_INIT,
    "plcopen",
    "PLCOpen Function Blocks for Python",
    -1,
    plcopen_methods
};

PyMODINIT_FUNC PyInit_plcopen(void) {
    PyObject* m;
    
    /* 准备类型 */
    if (PyType_Ready(&PyPIDType) < 0) {
        return NULL;
    }
    if (PyType_Ready(&PyPT1Type) < 0) {
        return NULL;
    }
    
    /* 创建模块 */
    m = PyModule_Create(&plcopenmodule);
    if (m == NULL) {
        return NULL;
    }
    
    /* 添加类型 */
    Py_INCREF(&PyPIDType);
    if (PyModule_AddObject(m, "PID", (PyObject*)&PyPIDType) < 0) {
        Py_DECREF(&PyPIDType);
        Py_DECREF(m);
        return NULL;
    }
    
    Py_INCREF(&PyPT1Type);
    if (PyModule_AddObject(m, "PT1", (PyObject*)&PyPT1Type) < 0) {
        Py_DECREF(&PyPT1Type);
        Py_DECREF(m);
        return NULL;
    }
    
    /* 添加版本信息 */
    PyModule_AddStringConstant(m, "__version__", "1.0.0");
    
    return m;
}
